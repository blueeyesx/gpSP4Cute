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
#include <QSettings>

controlsettings::controlsettings( int dpadSettings, int hiddenABButtons, int touchScale, QWidget *parent)
    : QWidget(parent)
{
    ui.setupUi(this);
    ui.dpadSettings->setCurrentIndex( dpadSettings );
    Q_UNUSED(hiddenABButtons);
    ui.touchScale->setValue( touchScale );
    setTouchButtonIndex(ui.touchButtonIndex->currentIndex());

    connect(ui.keyconfigButton, SIGNAL(clicked()), this, SLOT(keyConfig()));
    connect(ui.dpadSettings, SIGNAL(currentIndexChanged(int)), this, SLOT(setDPadSettings(int)));
    connect(ui.touchScale, SIGNAL(valueChanged(int)), this, SLOT(setTouchScale(int)));
    connect(ui.editTouchLayoutButton, SIGNAL(clicked()), this, SLOT(editTouchLayout()));
    connect(ui.resetTouchLayoutButton, SIGNAL(clicked()), this, SLOT(resetTouchLayout()));
    connect(ui.touchButtonIndex, SIGNAL(currentIndexChanged(int)), this, SLOT(setTouchButtonIndex(int)));
    connect(ui.touchButtonSize, SIGNAL(valueChanged(int)), this, SLOT(setTouchButtonSize(int)));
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
            tr("Restore all touchscreen button positions and sizes to default?"),
            QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes) {
        QSettings settings;
        for (int i = 0; i < 8; ++i)
            settings.remove(QString("gpsp_touch_size_v1_%1").arg(i));
        settings.sync();
        ui.touchButtonSize->blockSignals(true);
        ui.touchButtonSize->setValue(100);
        ui.touchButtonSize->blockSignals(false);
        emit resetTouchLayoutRequested();
    }
}

void controlsettings::setTouchButtonIndex(int index)
{
    QSettings settings;
    int size = settings.value(QString("gpsp_touch_size_v1_%1").arg(index), 100).toInt();
    ui.touchButtonSize->blockSignals(true);
    ui.touchButtonSize->setValue(qBound(60, size, 160));
    ui.touchButtonSize->blockSignals(false);
}

void controlsettings::setTouchButtonSize(int size)
{
    QSettings settings;
    settings.setValue(QString("gpsp_touch_size_v1_%1").arg(ui.touchButtonIndex->currentIndex()), qBound(60, size, 160));
    settings.sync();
    // Mark the settings as changed so Continue applies the new size immediately.
    emit touchScale(ui.touchScale->value());
}
