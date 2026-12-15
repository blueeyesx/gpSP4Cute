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

#include "viewcontroller.h"
#include "cuteDebug.h"

// Needed Symbian specific headers
#ifdef Q_OS_SYMBIAN
#include <eikenv.h>
#include <eikappui.h>
#include <aknenv.h>
#include <aknappui.h>
#include <e32keys.h>
#endif

ViewController::ViewController()
{

#if defined(Q_OS_SYMBIAN)
    CAknAppUi* appUi = dynamic_cast<CAknAppUi*> (CEikonEnv::Static()->AppUi());
    TRAPD(error, 
    if (appUi) {
     // Lock application orientation into landscape
     appUi->SetOrientationL(CAknAppUi::EAppUiOrientationLandscape);
     appUi->SetKeyEventFlags(CAknAppUi::EDisableSendKeyShort|CAknAppUi::EDisableSendKeyLong);

    }
    );
    
    // Menu / End / camera keys are only captured while a game is running
    // (see captureGameKeys), so the menu screen can still be left with them.
    iKeysCaptured = false;
    iMenuKeyHandle = iMenuKeyHandle2 = iNoKeyHandle = iNoKeyHandle2 = iCameraKeyHandle = 0;

#endif
    
    remotekeys = new QRemoteControlKeys();
	 
    emuView = new gpsp4Qt();
    //emuView->setGeometry(QRect(0, 0, 640, 360));
    emuView->setRemoteControl( remotekeys );
    emuView->hide();
    
    settingsView = new EmuSettings();
    settingsView->setRemoteControl( remotekeys );
    settingsView->show();
    
    connect(settingsView, SIGNAL(LoadROM( QString,TGPSPSettings)), this, SLOT(loadROM( QString,TGPSPSettings)));
    
    connect(settingsView, SIGNAL(LoadState( int )), this, SLOT(LoadState( int )));
    connect(settingsView, SIGNAL(SaveState( int )), this, SLOT(SaveState( int )));
    connect(settingsView, SIGNAL(resetGame()), this, SLOT(reset()));
    connect(settingsView, SIGNAL(continueGame()), this, SLOT(continueGame()));
    
    connect(settingsView, SIGNAL(updateSettings(TGPSPSettings)), emuView, SLOT(updateSettings(TGPSPSettings)));
    connect(settingsView, SIGNAL(editTouchLayoutRequested()), this, SLOT(startTouchLayoutEdit()));
    connect(settingsView, SIGNAL(resetTouchLayoutRequested()), emuView, SLOT(resetTouchLayout()));
    
    connect(emuView, SIGNAL(showmenu()), this, SLOT(showSettings()));
}

ViewController::~ViewController()
{
	releaseGameKeys();
	delete remotekeys;
	delete settingsView;
	delete emuView;
}

void ViewController::captureGameKeys()
{
#if defined(Q_OS_SYMBIAN)
    if( iKeysCaptured )
        return;
    RWindowGroup& root = CEikonEnv::Static()->RootWin();
    iMenuKeyHandle = root.CaptureKeyUpAndDowns(EStdKeyMenu, 0, 0);
    iMenuKeyHandle2 = root.CaptureKeyUpAndDowns(EStdKeyApplication0, 0, 0);
    iNoKeyHandle = root.CaptureKeyUpAndDowns(EStdKeyNo, 0, 0);
    iNoKeyHandle2 = root.CaptureKey( EKeyNo, 0, 0 );
    iCameraKeyHandle = root.CaptureKey( EKeyDevice7, 0, 0 );
    iKeysCaptured = true;
#endif
}

void ViewController::releaseGameKeys()
{
#if defined(Q_OS_SYMBIAN)
    if( !iKeysCaptured )
        return;
    RWindowGroup& root = CEikonEnv::Static()->RootWin();
    root.CancelCaptureKeyUpAndDowns(iMenuKeyHandle);
    root.CancelCaptureKeyUpAndDowns(iMenuKeyHandle2);
    root.CancelCaptureKeyUpAndDowns(iNoKeyHandle);
    root.CancelCaptureKey(iCameraKeyHandle);
    root.CancelCaptureKey(iNoKeyHandle2);
    iKeysCaptured = false;
#endif
}

// hide the menu and give the game view the keyboard focus
void ViewController::showGame()
{
    settingsView->hide();
    captureGameKeys();
    emuView->show();
    emuView->activateWindow();
    emuView->setFocus( Qt::ActiveWindowFocusReason );
}


void ViewController::loadROM( QString rom, TGPSPSettings antSettings )
    {
    __DEBUG_IN

    showGame();
    
    emuView->LoadROM( rom, antSettings );
    
    __DEBUG_OUT
    }

void ViewController::showSettings()
	{
	emuView->hide();
	releaseGameKeys();
	settingsView->show();
	settingsView->activateWindow();
	}

void ViewController::startTouchLayoutEdit()
{
    settingsView->hide();
    captureGameKeys();
    emuView->show();
    emuView->activateWindow();
    emuView->beginTouchLayoutEdit();
    emuView->setFocus(Qt::ActiveWindowFocusReason);
}

void ViewController::LoadState( int state )
	{
	__DEBUG_IN
	showGame();
	
	emuView->LoadState( state );
	__DEBUG_OUT
	}

void ViewController::SaveState( int state )
	{
	__DEBUG_IN
	showGame();
	
	emuView->SaveState( state );
	__DEBUG_OUT
	}

void ViewController::reset()
	{
	__DEBUG_IN
	showGame();
	
	emuView->reset();
	__DEBUG_OUT
	}

void ViewController::continueGame()
	{
	__DEBUG_IN
	showGame();
	
	emuView->continueGame();
	__DEBUG_OUT
	}
