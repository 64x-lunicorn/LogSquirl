/*
 * Copyright (C) 2026 LogSquirl Contributors
 *
 * This file is part of LogSquirl.
 *
 * LogSquirl is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * LogSquirl is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with LogSquirl.  If not, see <http://www.gnu.org/licenses/>.
 */

#include "sidebartab.h"

#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPushButton>
#include <QSet>
#include <QShowEvent>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include "plugingroup.h"
#include "soloselection.h"
#include "spacing.h"

namespace {

// What an item keeps of the group or entry it shows. The name of an entry is
// at Qt::UserRole, that of a group as given, without its Source. A section's
// item is marked at IsSectionRole. What the Expansion knows a section or group
// by is at ExpansionKeyRole. A group's id, or its name without one, is at
// GroupIdRole; the hidden section is marked at IsHiddenSectionRole (#1000).
constexpr int NameRole = Qt::UserRole;
constexpr int KeyRole = Qt::UserRole + 1;
constexpr int PatternRole = Qt::UserRole + 2;
constexpr int IsSectionRole = Qt::UserRole + 3;
constexpr int ExpansionKeyRole = Qt::UserRole + 4;
constexpr int GroupIdRole = Qt::UserRole + 5;
constexpr int IsHiddenSectionRole = Qt::UserRole + 6;

QString entryText( const SidebarTab::Entry& entry )
{
    if ( entry.name != entry.pattern && !entry.name.isEmpty() ) {
        return entry.name + QStringLiteral( "  —  " ) + entry.pattern;
    }
    return entry.pattern;
}

// Whether the group or entry has a check of its own.
bool isCheck( const QTreeWidgetItem* item )
{
    return item->childCount() == 0 && !item->data( 0, KeyRole ).toString().isEmpty();
}

bool isSection( const QTreeWidgetItem* item )
{
    return item->data( 0, IsSectionRole ).toBool();
}

QString expansionKey( const QTreeWidgetItem* item )
{
    return item->data( 0, ExpansionKeyRole ).toString();
}

bool isHiddenSection( const QTreeWidgetItem* item )
{
    return item->data( 0, IsHiddenSectionRole ).toBool();
}

// Whether the group has a checked entry, or is a checked check of its own.
bool hasCheckedEntry( const QTreeWidgetItem* group )
{
    if ( isCheck( group ) ) {
        return group->checkState( 0 ) == Qt::Checked;
    }
    for ( int e = 0; e < group->childCount(); ++e ) {
        if ( group->child( e )->checkState( 0 ) == Qt::Checked ) {
            return true;
        }
    }
    return false;
}

// What the rule says of a section or group the Expansion does not know
// (#999): a section is expanded, a group when one of its entries is checked.
// The hidden section is expanded when one of its groups is (#1000).
bool expandedByRule( const QTreeWidgetItem* item )
{
    if ( isHiddenSection( item ) ) {
        for ( int g = 0; g < item->childCount(); ++g ) {
            if ( hasCheckedEntry( item->child( g ) ) ) {
                return true;
            }
        }
        return false;
    }
    if ( isSection( item ) ) {
        return true;
    }
    return hasCheckedEntry( item );
}

} // namespace

SidebarTab::SidebarTab( const QString& searchPlaceholder, QWidget* parent )
    : QWidget( parent )
{
    // Margins and spacings on the spacing scale (ADR 0030, #1005).
    auto* mainLayout = new QVBoxLayout( this );
    mainLayout->setContentsMargins( Spacing::Small, Spacing::Small, Spacing::Small,
                                    Spacing::Small );
    mainLayout->setSpacing( Spacing::ControlSpacing );

    searchBox_ = new QLineEdit( this );
    searchBox_->setPlaceholderText( searchPlaceholder );
    searchBox_->setClearButtonEnabled( true );
    mainLayout->addWidget( searchBox_ );

    tree_ = new QTreeWidget( this );
    tree_->setHeaderHidden( true );
    tree_->setRootIsDecorated( true );
    mainLayout->addWidget( tree_ );

    // The units are the entries, and a group without entries that is a check
    // of its own (#889); the sections are headings (#998).
    solo_ = new SoloSelection(
        tree_,
        []( const QTreeWidgetItem* item ) {
            return item->childCount() > 0 ? QString{} : item->data( 0, KeyRole ).toString();
        },
        isSection );
    connect( solo_, &SoloSelection::checksChanged, this, &SidebarTab::tellChecksChanged );
    connect( solo_, &SoloSelection::uncheckAllUndone, this, [ this ] { restoreKept(); } );
    solo_->setMenuExtension(
        [ this ]( QMenu& menu, QTreeWidgetItem* item ) { addHideAction( menu, item ); } );

    emptyHint_ = new QLabel( this );
    emptyHint_->setWordWrap( true );
    emptyHint_->hide();
    mainLayout->addWidget( emptyHint_ );

    // Uncheck All and Edit..., plain push buttons of the standard height.
    auto* buttonsLayout = new QHBoxLayout;
    buttonsLayout->setSpacing( Spacing::ControlSpacing );
    uncheckAllButton_ = new QPushButton( tr( "Uncheck All" ), this );
    uncheckAllButton_->setEnabled( false );
    editButton_ = new QPushButton( tr( "Edit..." ), this );
    buttonsLayout->addWidget( uncheckAllButton_ );
    buttonsLayout->addStretch();
    buttonsLayout->addWidget( editButton_ );
    mainLayout->addLayout( buttonsLayout );

    checksTimer_ = new QTimer( this );
    checksTimer_->setSingleShot( true );
    checksTimer_->setInterval( 0 );
    connect( checksTimer_, &QTimer::timeout, this, &SidebarTab::tellChecksChanged );

    connect( searchBox_, &QLineEdit::textChanged, this, &SidebarTab::onSearchTextChanged );
    connect( tree_, &QTreeWidget::itemChanged, this, &SidebarTab::onItemChanged );
    connect( tree_, &QTreeWidget::itemDoubleClicked, this, &SidebarTab::onItemDoubleClicked );
    connect( tree_, &QTreeWidget::itemExpanded, this,
             [ this ]( QTreeWidgetItem* item ) { rememberExpanded( item, true ); } );
    connect( tree_, &QTreeWidget::itemCollapsed, this,
             [ this ]( QTreeWidgetItem* item ) { rememberExpanded( item, false ); } );
    connect( uncheckAllButton_, &QPushButton::clicked, this, &SidebarTab::uncheckAll );
    connect( editButton_, &QPushButton::clicked, this, &SidebarTab::editRequested );
}

void SidebarTab::forgetPreviousSelection()
{
    solo_->forget();
}

void SidebarTab::setSections( const QList<Section>& sections )
{
    checksTimer_->stop();
    updatingTree_ = true;

    // What is expanded is kept in the Expansion, not in the items: the tree
    // is built again on every tab brought to the front (#998, #999).
    tree_->clear();

    bool anyGroup = false;
    for ( const auto& section : sections ) {
        if ( section.groups.isEmpty() ) {
            continue;
        }
        anyGroup = true;

        // A heading, as in the dialog's GroupList: no check, and not part of
        // its groups' tristate. Enabled, as a disabled item disables its
        // children too.
        auto* sectionItem = new QTreeWidgetItem( tree_ );
        sectionItem->setText( 0, section.title );
        sectionItem->setData( 0, IsSectionRole, true );
        const auto sectionKey = section.id.isEmpty() ? section.title : section.id;
        sectionItem->setData( 0, ExpansionKeyRole, sectionKey );
        sectionItem->setData( 0, IsHiddenSectionRole, section.hidden );
        sectionItem->setFlags( Qt::ItemIsEnabled );
        auto font = sectionItem->font( 0 );
        font.setBold( true );
        sectionItem->setFont( 0, font );

        for ( const auto& group : section.groups ) {
            auto* groupItem = new QTreeWidgetItem( sectionItem );
            switch ( group.kind ) {
            case Group::Kind::Own:
                groupItem->setText( 0, group.name );
                groupItem->setToolTip( 0, SoloSelection::doubleClickHint() );
                break;
            case Group::Kind::Plugin:
                groupItem->setText( 0, pluginGroupShownName( group.name, group.pluginName ) );
                groupItem->setToolTip(
                    0, SoloSelection::toolTipWithHint(
                           tr( "Shipped by the plugin %1" ).arg( group.pluginName ) ) );
                break;
            case Group::Kind::Team:
                // The section says it is a Team group (#998).
                groupItem->setText( 0, group.name );
                groupItem->setToolTip( 0, SoloSelection::toolTipWithHint( tr(
                                              "A Team group, shared through the Team Folder" ) ) );
                break;
            }
            groupItem->setFlags( groupItem->flags() | Qt::ItemIsAutoTristate
                                 | Qt::ItemIsUserCheckable );
            groupItem->setData( 0, NameRole, group.name );
            groupItem->setData( 0, KeyRole, group.key );
            const auto groupId = group.id.isEmpty() ? group.name : group.id;
            groupItem->setData( 0, GroupIdRole, groupId );
            groupItem->setData( 0, ExpansionKeyRole, sectionKey + QChar( u'\x1f' ) + groupId );
            if ( group.entries.isEmpty() && !group.key.isEmpty() ) {
                groupItem->setCheckState( 0, group.checked ? Qt::Checked : Qt::Unchecked );
            }

            for ( const auto& entry : group.entries ) {
                auto* entryItem = new QTreeWidgetItem( groupItem );
                entryItem->setText( 0, entryText( entry ) );
                entryItem->setToolTip( 0, SoloSelection::toolTipWithHint( entry.pattern ) );
                entryItem->setFlags( entryItem->flags() | Qt::ItemIsUserCheckable );
                entryItem->setData( 0, NameRole, entry.name );
                entryItem->setData( 0, KeyRole, entry.key );
                entryItem->setData( 0, PatternRole, entry.pattern );
                entryItem->setCheckState( 0, entry.checked ? Qt::Checked : Qt::Unchecked );
            }
        }
    }

    // The checks handed over are not checked by the user: they expand
    // nothing that is collapsed.
    checkedSeen_ = checkedEntryKeys();
    const auto learned = learnNewItems();
    applySearch();
    updatingTree_ = false;

    emptyHint_->setVisible( !anyGroup && !emptyHint_->text().isEmpty() );
    updateUncheckAllEnabled();

    if ( learned ) {
        Q_EMIT expansionChanged();
    }
}

void SidebarTab::setExpansion( const Expansion& expansion )
{
    expansion_ = expansion;
    updatingTree_ = true;
    applyExpansion();
    updatingTree_ = false;
}

SidebarTab::Expansion SidebarTab::expansion() const
{
    return expansion_;
}

bool SidebarTab::isSearching() const
{
    return !searchBox_->text().trimmed().isEmpty();
}

bool SidebarTab::learnNewItems()
{
    bool learned = false;
    const auto learn = [ this, &learned ]( const QTreeWidgetItem* item ) {
        if ( !expansion_.contains( expansionKey( item ) ) ) {
            expansion_.insert( expansionKey( item ), expandedByRule( item ) );
            learned = true;
        }
    };
    for ( int s = 0; s < tree_->topLevelItemCount(); ++s ) {
        const auto* sectionItem = tree_->topLevelItem( s );
        learn( sectionItem );
        for ( int g = 0; g < sectionItem->childCount(); ++g ) {
            const auto* groupItem = sectionItem->child( g );
            const auto isNew = !expansion_.contains( expansionKey( groupItem ) );
            learn( groupItem );
            // A group new with a checked entry, such as one just hidden,
            // expands the collapsed hidden section: no check is out of sight
            // (#1000). Another section the user collapsed stays so (#999).
            if ( isNew && isHiddenSection( sectionItem )
                 && expansion_.value( expansionKey( groupItem ) )
                 && !expansion_.value( expansionKey( sectionItem ) ) ) {
                expansion_.insert( expansionKey( sectionItem ), true );
            }
        }
    }
    return learned;
}

void SidebarTab::applyExpansion()
{
    // While the search has text, what it shows is expanded; clearing it
    // brings back the Expansion, which it left alone (#999).
    const auto searching = isSearching();
    const auto expanded = [ this, searching ]( const QTreeWidgetItem* item ) {
        return searching || expansion_.value( expansionKey( item ), expandedByRule( item ) );
    };
    for ( int s = 0; s < tree_->topLevelItemCount(); ++s ) {
        auto* sectionItem = tree_->topLevelItem( s );
        sectionItem->setExpanded( expanded( sectionItem ) );
        for ( int g = 0; g < sectionItem->childCount(); ++g ) {
            auto* groupItem = sectionItem->child( g );
            groupItem->setExpanded( expanded( groupItem ) );
        }
    }
}

void SidebarTab::rememberExpanded( QTreeWidgetItem* item, bool expanded )
{
    // What the user expands or collapses while searching is the search's.
    if ( updatingTree_ || isSearching() ) {
        return;
    }
    expansion_.insert( expansionKey( item ), expanded );
    Q_EMIT expansionChanged();
}

QSet<QString> SidebarTab::checkedEntryKeys() const
{
    QSet<QString> keys;
    for ( const auto* groupItem : groupItems() ) {
        for ( int e = 0; e < groupItem->childCount(); ++e ) {
            const auto* entryItem = groupItem->child( e );
            if ( entryItem->checkState( 0 ) == Qt::Checked ) {
                keys.insert( entryItem->data( 0, KeyRole ).toString() );
            }
        }
    }
    return keys;
}

bool SidebarTab::expandNewlyChecked()
{
    const auto searching = isSearching();
    bool expanded = false;
    updatingTree_ = true;
    for ( auto* groupItem : groupItems() ) {
        for ( int e = 0; e < groupItem->childCount(); ++e ) {
            const auto* entryItem = groupItem->child( e );
            if ( entryItem->checkState( 0 ) != Qt::Checked
                 || checkedSeen_.contains( entryItem->data( 0, KeyRole ).toString() ) ) {
                continue;
            }
            // The hidden section too, such as after a restore (#1000); another
            // section the user collapsed stays so (#999).
            QList<QTreeWidgetItem*> toExpand{ groupItem };
            if ( isHiddenSection( groupItem->parent() ) ) {
                toExpand.prepend( groupItem->parent() );
            }
            for ( auto* item : toExpand ) {
                if ( !expansion_.value( expansionKey( item ) ) ) {
                    expansion_.insert( expansionKey( item ), true );
                    expanded = true;
                }
                // While searching, the group is expanded already.
                if ( !searching ) {
                    item->setExpanded( true );
                }
            }
            break;
        }
    }
    updatingTree_ = false;
    checkedSeen_ = checkedEntryKeys();
    return expanded;
}

QList<QTreeWidgetItem*> SidebarTab::groupItems() const
{
    QList<QTreeWidgetItem*> groups;
    for ( int s = 0; s < tree_->topLevelItemCount(); ++s ) {
        const auto* sectionItem = tree_->topLevelItem( s );
        for ( int g = 0; g < sectionItem->childCount(); ++g ) {
            groups.append( sectionItem->child( g ) );
        }
    }
    return groups;
}

void SidebarTab::showEvent( QShowEvent* event )
{
    QWidget::showEvent( event );
    // Rows laid out before the tab was placed in the sidebar keep the height
    // they had without the Theme's padding until laid out again (#924).
    tree_->doItemsLayout();
}

void SidebarTab::setEmptyHint( const QString& hint )
{
    emptyHint_->setText( hint );
    emptyHint_->setVisible( tree_->topLevelItemCount() == 0 && !hint.isEmpty() );
}

void SidebarTab::applySearch()
{
    const auto searchText = searchBox_->text().trimmed();
    const auto matches = [ &searchText ]( const QTreeWidgetItem* item, int role ) {
        return item->data( 0, role ).toString().contains( searchText, Qt::CaseInsensitive );
    };

    for ( auto* groupItem : groupItems() ) {
        // A group whose name matches shows all its entries.
        const bool groupMatches = searchText.isEmpty() || matches( groupItem, NameRole );
        bool anyEntryShown = false;
        for ( int e = 0; e < groupItem->childCount(); ++e ) {
            auto* entryItem = groupItem->child( e );
            // An entry the search does not show keeps its check (#901).
            const bool shown = groupMatches || matches( entryItem, NameRole )
                               || matches( entryItem, PatternRole );
            entryItem->setHidden( !shown );
            anyEntryShown = anyEntryShown || shown;
        }
        // A group without entries shows while there is no search, or when it
        // is a check of its own whose name matches.
        const bool groupShown
            = searchText.isEmpty() || anyEntryShown || ( groupMatches && isCheck( groupItem ) );
        groupItem->setHidden( !groupShown );
    }

    // A section shows while the search shows one of its groups (#998).
    for ( int s = 0; s < tree_->topLevelItemCount(); ++s ) {
        auto* sectionItem = tree_->topLevelItem( s );
        bool anyGroupShown = false;
        for ( int g = 0; g < sectionItem->childCount() && !anyGroupShown; ++g ) {
            anyGroupShown = !sectionItem->child( g )->isHidden();
        }
        sectionItem->setHidden( !anyGroupShown );
    }

    applyExpansion();
}

void SidebarTab::onItemChanged( QTreeWidgetItem* item, int column )
{
    Q_UNUSED( item );
    Q_UNUSED( column );
    if ( updatingTree_ ) {
        return;
    }
    checksTimer_->start();
}

void SidebarTab::onItemDoubleClicked( QTreeWidgetItem* item, int column )
{
    Q_UNUSED( column );
    if ( item == nullptr ) {
        return;
    }
    // Solo: only the entry double-clicked, or the entries of the group, stay
    // checked across all groups, whatever the search shows. A section is no
    // check: SoloSelection leaves it alone (#998).
    solo_->showOnly( item );
}

void SidebarTab::onSearchTextChanged( const QString& text )
{
    Q_UNUSED( text );
    updatingTree_ = true;
    applySearch();
    updatingTree_ = false;
    Q_EMIT searchChanged();
}

void SidebarTab::uncheckAll()
{
    // Every check of the tree, whatever the search shows and whether its
    // group is collapsed or not, and remembered for "Restore previous
    // selection" (#1001), and those the tab built on this one keeps outside
    // the tree. SoloSelection tells checksChanged() once.
    uncheckAllKept();
    solo_->uncheckAll();
}

void SidebarTab::addHideAction( QMenu& menu, const QTreeWidgetItem* item )
{
    if ( item == nullptr || isSection( item ) || item->parent() == nullptr
         || !isSection( item->parent() ) ) {
        return;
    }
    const auto groupId = item->data( 0, GroupIdRole ).toString();
    menu.addSeparator();
    // Whole groups only, never a single entry (#1000). The tab built on this
    // one decides; the tree may be built again while the menu is open, so
    // the action keeps the group's id, not the item.
    if ( isHiddenSection( item->parent() ) ) {
        connect( menu.addAction( tr( "Show in sidebar" ) ), &QAction::triggered, this,
                 [ this, groupId ] { Q_EMIT showGroupRequested( groupId ); } );
    }
    else {
        connect( menu.addAction( tr( "Hide from sidebar" ) ), &QAction::triggered, this,
                 [ this, groupId ] { Q_EMIT hideGroupRequested( groupId ); } );
    }
}

void SidebarTab::updateUncheckAllEnabled()
{
    uncheckAllButton_->setEnabled( !checkedKeys().isEmpty() );
}

QStringList SidebarTab::checkedKeys() const
{
    return keysWithCheck( true );
}

QStringList SidebarTab::uncheckedKeys() const
{
    return keysWithCheck( false );
}

QStringList SidebarTab::keysWithCheck( bool checked ) const
{
    const auto hasCheck = [ checked ]( const QTreeWidgetItem* item ) {
        return ( item->checkState( 0 ) == Qt::Checked ) == checked;
    };

    QStringList keys;
    for ( const auto* groupItem : groupItems() ) {
        if ( isCheck( groupItem ) && hasCheck( groupItem ) ) {
            keys.append( groupItem->data( 0, KeyRole ).toString() );
        }
        for ( int e = 0; e < groupItem->childCount(); ++e ) {
            const auto* entryItem = groupItem->child( e );
            if ( hasCheck( entryItem ) ) {
                keys.append( entryItem->data( 0, KeyRole ).toString() );
            }
        }
    }
    return keys;
}

void SidebarTab::tellChecksChanged()
{
    checksTimer_->stop();
    // A check expands its collapsed group; an uncheck collapses nothing
    // (#999).
    if ( expandNewlyChecked() ) {
        Q_EMIT expansionChanged();
    }
    updateUncheckAllEnabled();
    Q_EMIT checksChanged();
}
