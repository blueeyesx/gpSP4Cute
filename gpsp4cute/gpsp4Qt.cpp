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

#include "gpsp4Qt.h"
#ifdef Q_OS_SYMBIAN
#include <e32keys.h>
#endif
#include "gpspadaptation.h"

#include "cuteDebug.h"
#include "symbian_memory_handler.h"  
#include "input.h"
#include "gpspSettings.h"
#include "buttonpositions.h"

uint KAntKeyTable[10]={BUTTON_UP,BUTTON_DOWN,BUTTON_LEFT,BUTTON_RIGHT,BUTTON_A,
		BUTTON_B,BUTTON_L,BUTTON_R,BUTTON_START,BUTTON_SELECT};

// Default physical key bindings (used for every slot that has no custom
// binding from the "Controls > Key config" dialog).  Written for the Nokia
// E6 QWERTY keyboard, but any Symbian keyboard that sends these keys works.
// Slot order = KAntKeyTable: UP, DOWN, LEFT, RIGHT, A, B, L, R, START, SELECT
static const int KMaxDefaultKeys = 3;
static const int KDefaultKeys[10][KMaxDefaultKeys] = {
    { Qt::Key_Up,        0,               0 },
    { Qt::Key_Down,      0,               0 },
    { Qt::Key_Left,      0,               0 },
    { Qt::Key_Right,     0,               0 },
    { Qt::Key_X,         Qt::Key_Select,  Qt::Key_D },
    { Qt::Key_Z,         Qt::Key_C,       0 },
    { Qt::Key_A,         Qt::Key_Q,       0 },
    { Qt::Key_S,         Qt::Key_W,       0 },
    { Qt::Key_Return,    Qt::Key_Enter,   Qt::Key_Space },
    { Qt::Key_V,         0,              0 }
};

// Same defaults by Symbian scan code, in case Qt maps a key differently.
static bool defaultScanMatch(int slot, quint32 scan)
{
#ifdef Q_OS_SYMBIAN
    switch (slot)
        {
        case 0: return scan == (quint32)EStdKeyUpArrow;
        case 1: return scan == (quint32)EStdKeyDownArrow;
        case 2: return scan == (quint32)EStdKeyLeftArrow;
        case 3: return scan == (quint32)EStdKeyRightArrow;
        case 4: return scan == (quint32)EStdKeyDevice3;
        case 8: return scan == (quint32)EStdKeyEnter || scan == (quint32)EStdKeySpace;
        case 9: return scan == (quint32)EStdKeyBackspace;
        default: break;
        }
#else
    Q_UNUSED(slot);
    Q_UNUSED(scan);
#endif
    return false;
}

MEmulatorAdaptation* g_adaption;

//gpsp general includes for the blit
#include "common.h"

extern u16* g_screenptr;

gpsp4Qt::gpsp4Qt(QWidget *parent)
    : QWidget(parent), m_buf(NULL), m_softKeys(0), m_hardKeys(0), m_errorDialog(NULL), m_inMenu(false)
{
    // sane defaults until the real settings arrive from the menu
    m_settings.iVersion = 0;
    for (int i = 0; i < 10; i++)
        m_settings.iScanKeyTable[i] = 0;
    m_settings.iShowFPS = false;
    m_settings.iAudioOn = false;
    m_settings.iVolume = 4;
    m_settings.iDpadSettings = 0;
    m_settings.iButtonSettings = 0;
    m_settings.iButtonOpacity = 4;
    m_settings.iTouchScale = 100;
    m_touchScale = 100;
    m_settings.iStretch = TGPSPSettings::EMedium;
    m_settings.iLastSlot = 0;
    m_buttonOpacity = m_settings.iButtonOpacity;
    m_stretch = m_settings.iStretch;
    m_screenHeight = SCREEN_HEIGHT;
    QWidget::setAttribute(Qt::WA_AcceptTouchEvents);
    QThread::currentThread()->setPriority( QThread::NormalPriority );
    showFullScreen();
    setFocusPolicy(Qt::StrongFocus);
	
    //create button widgets
   
    m_dpad = new DPadWidget( this );
    connect(m_dpad, SIGNAL(showMenu()), this, SLOT( showAntSnesMenu()) );
    
    m_rightButtons = new rightbuttonwidget( this );

    m_audio = new CAntAudio();
    
    m_adaptation = new gpspadaptation( this, m_audio );
    
    //connect all adaptation stuff
    connect(this, SIGNAL(Start()), m_adaptation, SLOT(Start()) );
    connect(this, SIGNAL(Stop()), m_adaptation, SLOT(Stop()) );
     
    connect(this, SIGNAL(saveState(int)), m_adaptation, SLOT(savegpspState(int)) );
    connect(this, SIGNAL(loadState(int)), m_adaptation, SLOT(loadgpspState(int)) );
    connect(this, SIGNAL(resetgpsp()), m_adaptation, SLOT(ResetGame()) );
    connect(this, SIGNAL(exitgpsp()), m_adaptation, SLOT(exitgpsp()) );
    connect(this, SIGNAL(doLoadROM(QString,TGPSPSettings)), m_adaptation, SLOT(LoadRom(QString,TGPSPSettings)) );
    connect(m_adaptation, SIGNAL(dispatchErrorNote(QString)), this, SLOT(showErrorNote(QString)) );
    
    connect(this, SIGNAL(Start()), this, SLOT(listencontrols()) );
    
    g_adaption = this;
    //create graphics for the button overlay
    LoadButtons();
    
}

gpsp4Qt::~gpsp4Qt()
{
    delete m_dpad;
}

void gpsp4Qt::render()
{
    __DEBUG_IN
    __DEBUG2("Rendering.. QThread::currentThreadId():", QThread::currentThreadId());

    if (m_buf != NULL)
    {
        delete m_buf;
        m_buf = NULL;
    }

    __DEBUG1("creating buffer")
    m_buf = new QImage( (uchar*)g_screenptr, GBA_SCREEN_WIDTH, GBA_SCREEN_HEIGHT, GBA_BYTES_PER_LINE, QImage::Format_RGB16);

    if ( m_buttonOpacity != m_settings.iButtonOpacity )
    {
        m_buttonOpacity = m_settings.iButtonOpacity;
        LoadButtons();
    }
    __DEBUG1("calling repaint")
    repaint();
    __DEBUG_OUT
}

QRect gpsp4Qt::gameRect() const
{
    const int w = width();
    const int h = height();

    // "FullScreen": stretch over the whole screen
    if (m_settings.iStretch == TGPSPSettings::EFullScreen)
        return QRect(0, 0, w, h);

    // "keep aspect ratio": GBA is 3:2, centered with black bars
    int gw = w;
    int gh = (w * GBA_SCREEN_HEIGHT) / GBA_SCREEN_WIDTH;
    if (gh > h)
        {
        gh = h;
        gw = (h * GBA_SCREEN_WIDTH) / GBA_SCREEN_HEIGHT;
        }
    return QRect((w - gw) / 2, (h - gh) / 2, gw, gh);
}

void gpsp4Qt::paintEvent(QPaintEvent *)
{
    __DEBUG_IN
    __DEBUG2("QThread::currentThreadId():", QThread::currentThreadId());

    QPainter painter;
    painter.begin(this);

    // The touch overlay was drawn for a 640x360 screen. The Nokia E6 is
    // 640x480 in landscape, so bottom/right items are anchored to the
    // real screen edges instead of fixed coordinates.
    const int offX = qMax(0, width() - SCREEN_WIDTH);
    const int offY = qMax(0, height() - SCREEN_HEIGHT);

    painter.fillRect(QRect(0, 0, width(), height()), QColor(0x11, 0x11, 0x11));

    if (m_buf != NULL)
        {
        painter.drawImage(gameRect(), *m_buf);
        }

    //Draw pad
    painter.save();
    painter.translate(width() / 2, height() / 2);
    painter.scale(m_touchScale / 100.0, m_touchScale / 100.0);
    painter.translate(-width() / 2, -height() / 2);
    painter.drawPixmap(tl_point, m_tlGraphics);
    painter.drawPixmap(dpad_point + QPoint(0, offY), m_dpadGraphics);
    painter.drawPixmap(tr_point + QPoint(offX, 0), m_trGraphics);
    painter.drawPixmap(buttons_point + QPoint(offX, offY), m_buttonsGraphics);
    painter.drawPixmap(menu_point, m_menuGraphics);
    painter.drawPixmap(start_select_point + QPoint(offX, 0), m_startSelectGraphics);
    painter.restore();

    if( m_settings.iShowFPS )
        {
        painter.setPen ( Qt::green );
        //TODO
       // painter.drawText ( showFPS_point, QString::number(g_fps) );
        }

    painter.end();
    __DEBUG_OUT
}

void gpsp4Qt::showEvent(QShowEvent* event)
{
    QWidget::showEvent(event);
    m_inMenu = false;
    m_hardKeys = 0;
    m_softKeys = 0;
    // physical keys only reach the widget that has the focus
    activateWindow();
    setFocus(Qt::ActiveWindowFocusReason);
}

void gpsp4Qt::hideEvent(QHideEvent* event)
{
    QWidget::hideEvent(event);
    m_hardKeys = 0;
    m_softKeys = 0;
}


bool gpsp4Qt::event(QEvent *event)
{
    switch (event->type())
    {
        case QEvent::TouchBegin:
        case QEvent::TouchUpdate:
        {
            QList<QTouchEvent::TouchPoint> touchPoints = (static_cast<QTouchEvent*>(event))->touchPoints();
            m_softKeys = 0;
            const int offX = qMax(0, width() - SCREEN_WIDTH);
            const int offY = qMax(0, height() - SCREEN_HEIGHT);
            for ( int i = 0; i < touchPoints.length(); i++ )
            {
                QTouchEvent::TouchPoint tp = touchPoints[i];
                if ( tp.state() == Qt::TouchPointPressed || tp.state() == Qt::TouchPointMoved || tp.state() == Qt::TouchPointStationary)
                {
                    const qreal scale = m_touchScale / 100.0;
                    const int tx = qRound(width() / 2.0 + (tp.screenPos().x() - width() / 2.0) / scale);
                    int ty = qRound(height() / 2.0 + (tp.screenPos().y() - height() / 2.0) / scale);
                    // Top Menu/L/Start/Select/R controls are translated to
                    // local hit-test coordinates. Lower pads remain bottom-anchored.
                    if ( ty >= TOP_BUTTON_Y && ty <= SIDE_BUTTON_Y + SMALLBUTTON_HEIGHT )
                        ty -= TOP_BUTTON_Y;
                    else if ( ty >= height() / 2 )
                        ty -= offY;

                    if ( tx < DPAD_WIDTH )
                    {
                        m_softKeys |= m_dpad->getGpspKeys(tx, ty);
                    }
                    else if ( tx > BUTTON_LEFT_POS + offX )
                    {
                        m_softKeys |= m_rightButtons->getGpspKeys(tx - BUTTON_LEFT_POS - offX, ty);
                    }
                }
            }

            event->accept();
            return true;
        }
        case QEvent::TouchEnd:
        {
            m_softKeys = 0;
            break;
        }
        case QEvent::FocusOut:
        {
            // losing focus (phone call, app switch) opens the menu, but not
            // when we are hiding ourselves or an error note took the focus
            if ( isVisible() && !m_inMenu && m_errorDialog == NULL )
                showAntSnesMenu();
            break;
        }
        default:
            break;
    }
    return QWidget::event(event);
}

void gpsp4Qt::setRemoteControl( QRemoteControlKeys* remote )
{
    m_remotecontrol = remote;
}

bool gpsp4Qt::isMenuKey(QKeyEvent* event) const
{
    switch (event->key())
        {
        case Qt::Key_Escape:
        case Qt::Key_Menu:
        case Qt::Key_Back:
        case Qt::Key_No:
        case Qt::Key_Context1:
        case Qt::Key_Context2:
        case Qt::Key_Backspace:
            return true;
        default:
            break;
        }
#ifdef Q_OS_SYMBIAN
    const quint32 scan = event->nativeScanCode();
    if ( scan == (quint32)EStdKeyMenu || scan == (quint32)EStdKeyApplication0
        || scan == (quint32)EStdKeyNo || scan == (quint32)EStdKeyEscape
        || scan == (quint32)EStdKeyDevice0 || scan == (quint32)EStdKeyDevice1
        || scan == (quint32)EStdKeyBackspace )
        return true;
#endif
    return false;
}

quint32 gpsp4Qt::hardKeyMask(QKeyEvent* event) const
{
    quint32 mask = 0;
    const quint32 scan = event->nativeScanCode();
    const int key = event->key();

    for (int i = 0; i < 10; i++)
        {
        const quint32 custom = m_settings.iScanKeyTable[i];
        if ( custom != 0 )
            {
            // user bound this slot in Controls > Key config
            if ( scan == custom )
                mask |= KAntKeyTable[i];
            }
        else
            {
            // no custom binding: use the built-in defaults
            bool match = defaultScanMatch(i, scan);
            for (int j = 0; !match && j < KMaxDefaultKeys; j++)
                {
                if ( KDefaultKeys[i][j] != 0 && KDefaultKeys[i][j] == key )
                    match = true;
                }
            if ( match )
                mask |= KAntKeyTable[i];
            }
        }
    return mask;
}

void gpsp4Qt::keyPressEvent( QKeyEvent * event)
{
    __DEBUG_IN
    __DEBUG2("key pressed, scancode is ", event->nativeScanCode() );

    if ( isMenuKey(event) )
        {
        if ( !event->isAutoRepeat() )
            showAntSnesMenu();
        event->accept();
        return;
        }

    const quint32 mask = hardKeyMask(event);
    if ( mask != 0 )
        {
        m_hardKeys |= mask;
        event->accept();
        }
    else
        {
        QWidget::keyPressEvent(event);
        }
}

void gpsp4Qt::keyReleaseEvent(QKeyEvent* event)
{
    __DEBUG_IN
    __DEBUG2("key released, scancode is ", event->nativeScanCode() );

    // auto-repeat releases are synthetic, the key is still down
    if ( event->isAutoRepeat() )
        {
        event->accept();
        return;
        }

    const quint32 mask = hardKeyMask(event);
    if ( mask != 0 )
        {
        m_hardKeys &= ~mask;
        event->accept();
        }
    else
        {
        QWidget::keyReleaseEvent(event);
        }
    __DEBUG_OUT
}

void gpsp4Qt::LoadROM(QString rom, TGPSPSettings antSettings )
{
    __DEBUG_IN
    m_currentROM = rom;
    updateSettings( antSettings );
    emit( doLoadROM( rom, antSettings ));
    emit(Start());
    __DEBUG_OUT
}

void gpsp4Qt::showAntSnesMenu()
{
    __DEBUG_IN
    if ( m_inMenu )
        return;
    m_inMenu = true;
    m_hardKeys = 0;
    m_softKeys = 0;
    emit( Stop() );
    emit( showmenu() );
    __DEBUG_OUT
}

void gpsp4Qt::LoadState( int state )
{
    __DEBUG_IN
    emit( loadState( state ) );
    __DEBUG2("state loaded", state);
    emit(Start());
    __DEBUG_OUT
}

void gpsp4Qt::SaveState( int state )
{
    __DEBUG_IN
    emit ( saveState( state ) );
    __DEBUG2("state saved", state);
    emit(Start());
    __DEBUG_OUT
}

void gpsp4Qt::reset()
{
    __DEBUG_IN
    emit( resetgpsp() );
    emit( Start() );
    __DEBUG_OUT
}

void gpsp4Qt::continueGame()
{
    emit( Start() );
}

void gpsp4Qt::updateSettings( TGPSPSettings antSettings )
{
    __DEBUG_IN
    m_settings = antSettings;
    m_touchScale = qBound(70, antSettings.iTouchScale, 130);
    m_dpad->setDpadMode( antSettings.iDpadSettings );
    m_rightButtons->setButtonSettings( antSettings.iButtonSettings );
    m_adaptation->updateSettings( antSettings );
    __DEBUG_OUT
}

void gpsp4Qt::showErrorNote( QString message )
{
    __DEBUG_IN
    emit(Stop());
    m_errorDialog = new cuteErrorDialog( message, this );
    connect(m_errorDialog, SIGNAL(notifiedUser()), this, SLOT(errorNoteDismissed()) );
    m_errorDialog->show();
    m_errorDialog->setFocus();
    __DEBUG_OUT
}

void gpsp4Qt::errorNoteDismissed()
{
    disconnect(m_errorDialog, SIGNAL(notifiedUser()), this, SLOT(errorNoteDismissed()) );
    delete m_errorDialog;
    m_errorDialog = NULL;
    emit(Start());
}


quint32 gpsp4Qt::getGpspKeys()
{
    return m_softKeys | m_hardKeys;
}

void gpsp4Qt::listencontrols()
{
    m_remotecontrol->subscribeKeyEvent(this);
}

void gpsp4Qt::LoadButtons()
{
    ApplyTransparency(m_dpadGraphics, ":/gfx/dpad.png");
    ApplyTransparency(m_buttonsGraphics, ":/gfx/BAButtons.png");
    ApplyTransparency(m_tlGraphics, ":/gfx/tl_button_top.png");
    ApplyTransparency(m_trGraphics, ":/gfx/tr_button_top.png");
    ApplyTransparency(m_startSelectGraphics, ":/gfx/select_start_buttons.png");
    ApplyTransparency(m_menuGraphics, ":/gfx/menu.png");

}

void gpsp4Qt::ApplyTransparency(QPixmap &pm, QString png)
{
    pm.load(png);
    QPixmap transparent(pm.size());
    transparent.fill(Qt::transparent);
    QPainter p(&transparent);
    p.setCompositionMode(QPainter::CompositionMode_Source);
    p.drawPixmap(0, 0, pm);
    p.setCompositionMode(QPainter::CompositionMode_DestinationIn);
    p.fillRect(transparent.rect(), QColor(0, 0, 0, (m_settings.iButtonOpacity * 255) / 4));
    p.end();
    pm = transparent;
}
