/* gpsp4cute
 *
 * Copyright (C) 2010 Summeli <summeli@summeli.fi>
 *
 * This program is free software; you can redistribute it and/or
 * modify it under the terms of the GNU General Public License as
 * published by the Free Software Foundation; either version 2 of
 * the License, or (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU
 * General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA
 */


#include "keyconfigdialog.h"

#include "cuteDebug.h"
//include the config file

keyconfigdialog::keyconfigdialog(QWidget *parent)
    : QWidget(parent)
{
	ui.setupUi(this);
	// without a focus policy the dialog never receives the physical keys
	setFocusPolicy(Qt::StrongFocus);
	ui.cancelButton->setFocusPolicy(Qt::NoFocus);
	
	connect(ui.cancelButton, SIGNAL(clicked()), this, SLOT(cancelClicked()));
	round = 0;
    updateText();
}

keyconfigdialog::~keyconfigdialog()
{

}

void keyconfigdialog::keyPressEvent( QKeyEvent * event)
    {
    // Holding a key must not skip through several bindings.
    if( event->isAutoRepeat() || round >= 10 )
        {
        event->accept();
        return;
        }

    if( event->key() != 0 )
        {
        __DEBUG2("keyPressEvent: native scancode is:", event->nativeScanCode());
        scanKeyTable[round] = event->nativeScanCode();
        }
    ++round;
    event->accept();
    if( round >= 10 )
        {
        emit(configDone());
        return;
        }
    updateText();
    }

void keyconfigdialog::cancelClicked()
    {
    if( round >= 10 )
        return;
    scanKeyTable[round] = 0;
    ++round;
    if( round >= 10 )
        emit(configDone());
    else
        updateText();
    }

quint32 keyconfigdialog::getKeyBind( int key )
	{
	return scanKeyTable[key];
	}

void keyconfigdialog::updateText()
{
    static const char* names[10] = {
        "UP", "DOWN", "LEFT", "RIGHT", "A", "B", "L", "R", "START", "SELECT"
    };
    if( round >= 10 )
        {
        ui.keyLabel->setText("All controls configured.");
        return;
        }
    ui.keyLabel->setText(QString("Press the %1 key\nor choose Skip to leave it unassigned.")
                         .arg(QString::fromLatin1(names[round])));
}
