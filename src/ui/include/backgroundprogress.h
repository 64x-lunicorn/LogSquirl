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

#ifndef LOGSQUIRL_BACKGROUNDPROGRESS_H
#define LOGSQUIRL_BACKGROUNDPROGRESS_H

class QProgressDialog;
class QWidget;

// A busy progress dialog for work in the background, beside the window
// `parent`, which stays in use: non-modal, shown only once the work has taken
// the usual minimum duration, and left to its owner to label and close.
QProgressDialog* newBackgroundProgressDialog( QWidget* parent );

#endif // LOGSQUIRL_BACKGROUNDPROGRESS_H
