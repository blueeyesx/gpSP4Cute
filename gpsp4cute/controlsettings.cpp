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


#include "controlsettings.h"

controlsettings::controlsettings( int dpadSettings, int hiddenABButtons, int touchScale, QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    ui.dpadSettings->setCurrentIndex( dpadSettings );
    Q_UNUSED(hiddenABButtons);
    ui.touchScale->setValue( touchScale );

    connect(ui.keyconfigButton, SIGNAL(clicked()), this, SLOT(keyConfig()));
    connect(ui.dpadSettings, SIGNAL(currentIndexChanged(int)), this, SLOT(setDPadSettings(int)));
    connect(ui.touchScale, SIGNAL(valueChanged(int)), this, SLOT(setTouchScale(int)));
    connect(ui.editTouchLayoutButton, SIGNAL(clicked()), this, SLOT(editTouchLayout()));
    connect(ui.resetTouchLayoutButton, SIGNAL(clicked()), this, SLOT(resetTouchLayout()));
}

controlsettings::~controlsettings()
{

}

void controlsettings::keyConfig()
{
    emit( runkeyconfig() );
}

void controlsettings::setDPadSettings( int settings )
{
    emit( dpadSettings(settings) );
}

void controlsettings::setButtonSettings( int settings )
{
    emit( buttonSettings( settings ));
}

void controlsettings::setTouchScale( int scale )
{
    emit( touchScale( scale ));
}

void controlsettings::editTouchLayout()
{
    emit startTouchLayoutEdit();
}

void controlsettings::resetTouchLayout()
{
    if (QMessageBox::question(this, tr("Reset Touch Buttons"),
            tr("Restore all touchscreen buttons to their default positions?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes)
        emit resetTouchLayoutRequested();
}
