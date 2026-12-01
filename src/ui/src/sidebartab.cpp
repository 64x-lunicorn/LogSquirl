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
#include <QPushButton>
#include <QSet>
#include <QShowEvent>
#include <QTimer>
#include <QTreeWidget>
#include <QTreeWidgetItem>
#include <QVBoxLayout>

#include "plugingroup.h"
#include "soloselection.h"

namespace {

// What an item keeps of the group or entry it shows. The name of an entry is
// at Qt::UserRole, that of a group as given, without its Source. A section's
// item is marked at IsSectionRole. What the Expansion knows a section or group
// by is at ExpansionKeyRole.
constexpr int NameRole = Qt::UserRole;
constexpr int KeyRole = Qt::UserRole + 1;
constexpr int PatternRole = Qt::UserRole + 2;
constexpr int IsSectionRole = Qt::UserRole + 3;
constexpr int ExpansionKeyRole = Qt::UserRole + 4;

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

// What the rule says of a section or group the Expansion does not know
// (#999): a section is expanded, a group when one of its entries is checked.
bool expandedByRule( const QTreeWidgetItem* item )
{
    if ( isSection( item ) ) {
        return true;
    }
    for ( int e = 0; e < item->childCount(); ++e ) {
        if ( item->child( e )->checkState( 0 ) == Qt::Checked ) {
            return true;
        }
    }
    return false;
}

} // namespace

SidebarTab::SidebarTab( const QString& searchPlaceholder, QWidget* parent )
    : QWidget( parent )
{
    auto* mainLayout = new QVBoxLayout( this );
    mainLayout->setContentsMargins( 6, 6, 6, 6 );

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

    emptyHint_ = new QLabel( this );
    emptyHint_->setWordWrap( true );
    emptyHint_->hide();
    mainLayout->addWidget( emptyHint_ );

    auto* buttonsLayout = new QHBoxLayout;
    selectAllButton_ = new QPushButton( tr( "Select All" ), this );
    deselectAllButton_ = new QPushButton( tr( "Deselect All" ), this );
    editButton_ = new QPushButton( tr( "Edit..." ), this );
    buttonsLayout->addWidget( selectAllButton_ );
    buttonsLayout->addWidget( deselectAllButton_ );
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
    connect( selectAllButton_, &QPushButton::clicked, this, &SidebarTab::selectAll );
    connect( deselectAllButton_, &QPushButton::clicked, this, &SidebarTab::deselectAll );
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
        sectionItem->setData( 0, ExpansionKeyRole, section.title );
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
            groupItem->setData( 0, ExpansionKeyRole,
                                section.title + QChar( u'\x1f' )
                                    + ( group.id.isEmpty() ? group.name : group.id ) );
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
            learn( sectionItem->child( g ) );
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
            if ( !expansion_.value( expansionKey( groupItem ) ) ) {
                expansion_.insert( expansionKey( groupItem ), true );
                expanded = true;
            }
            // While searching, the group is expanded already.
            if ( !searching ) {
                groupItem->setExpanded( true );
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

void SidebarTab::selectAll()
{
    setShownChecked( Qt::Checked );
}

void SidebarTab::deselectAll()
{
    setShownChecked( Qt::Unchecked );
}

void SidebarTab::setShownChecked( Qt::CheckState state )
{
    // What the search hides keeps its check (#901).
    updatingTree_ = true;
    for ( auto* groupItem : groupItems() ) {
        if ( groupItem->isHidden() ) {
            continue;
        }
        if ( isCheck( groupItem ) ) {
            groupItem->setCheckState( 0, state );
        }
        for ( int e = 0; e < groupItem->childCount(); ++e ) {
            if ( !groupItem->child( e )->isHidden() ) {
                groupItem->child( e )->setCheckState( 0, state );
            }
        }
    }
    updatingTree_ = false;
    tellChecksChanged();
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
    Q_EMIT checksChanged();
}
