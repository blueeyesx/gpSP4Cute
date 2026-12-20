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
#include "imagefilters.h"
#include "fsr1_cpu.h"
#ifdef Q_OS_SYMBIAN
#include <e32keys.h>
#endif
#include "gpspadaptation.h"

#include "cuteDebug.h"
#include "symbian_memory_handler.h"  
#include "input.h"
#include "gpspSettings.h"
#include "buttonpositions.h"

#include <QSettings>

// Scale2x pixel-art scaler. Each source pixel becomes a 2x2 block; only
// matching edge-neighbour patterns are blended into adjacent source colors.
static QImage scale2xPixelArt(const QImage &source)
{
    if (source.isNull())
        return QImage();

    const int width = source.width();
    const int height = source.height();
    QImage output(width * 2, height * 2, QImage::Format_RGB16);
    if (output.isNull())
        return QImage();

    for (int y = 0; y < height; ++y) {
        const quint16 *above = reinterpret_cast<const quint16 *>(
                    source.constScanLine(y > 0 ? y - 1 : y));
        const quint16 *middle = reinterpret_cast<const quint16 *>(
                    source.constScanLine(y));
        const quint16 *below = reinterpret_cast<const quint16 *>(
                    source.constScanLine(y + 1 < height ? y + 1 : y));
        quint16 *top = reinterpret_cast<quint16 *>(output.scanLine(y * 2));
        quint16 *bottom = reinterpret_cast<quint16 *>(output.scanLine(y * 2 + 1));

        for (int x = 0; x < width; ++x) {
            const quint16 B = above[x];
            const quint16 D = middle[x > 0 ? x - 1 : x];
            const quint16 E = middle[x];
            const quint16 F = middle[x + 1 < width ? x + 1 : x];
            const quint16 H = below[x];

            quint16 E0 = E, E1 = E, E2 = E, E3 = E;
            if (B != H && D != F) {
                if (D == B) E0 = D;
                if (B == F) E1 = F;
                if (D == H) E2 = D;
                if (H == F) E3 = F;
            }

            top[x * 2] = E0;
            top[x * 2 + 1] = E1;
            bottom[x * 2] = E2;
            bottom[x * 2 + 1] = E3;
        }
    }
    return output;
}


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
    : QWidget(parent), m_buf(NULL), m_xbrzFrameSkipCounter(0), m_fsrFrameSkipCounter(0), m_softKeys(0), m_hardKeys(0), m_errorDialog(NULL), m_inMenu(false), m_layoutEditMode(false), m_dragTouchIndex(-1)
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
    for (int i = 0; i < 8; ++i) m_touchSizes[i] = 100;
    // Read the #85 six-control layout first, then expand it into eight
    // independently movable controls.  New positions use a separate key
    // namespace so existing user layouts migrate without being overwritten.
    QPoint oldPos[6];
    oldPos[0] = dpad_point;
    oldPos[1] = buttons_point;
    oldPos[2] = menu_point;
    oldPos[3] = start_select_point;
    oldPos[4] = tl_point;
    oldPos[5] = tr_point;
    QSettings touchSettings;
    for (int i = 0; i < 6; ++i) {
        QString key = QString("gpsp_touch_pos_%1").arg(i);
        if (touchSettings.contains(key)) {
            QStringList xy = touchSettings.value(key).toStringList();
            if (xy.size() == 2) oldPos[i] = QPoint(xy[0].toInt(), xy[1].toInt());
        }
    }
    m_touchPositions[0] = oldPos[0];                         // D-Pad
    m_touchPositions[1] = oldPos[1] + QPoint(108, 4);      // A
    m_touchPositions[2] = oldPos[1] + QPoint(7, 107);      // B
    m_touchPositions[3] = oldPos[2];                         // Menu
    m_touchPositions[4] = oldPos[3];                         // Start
    m_touchPositions[5] = oldPos[3] + QPoint(40, 0);       // Select
    m_touchPositions[6] = oldPos[4];                         // L
    m_touchPositions[7] = oldPos[5];                         // R
    for (int i = 0; i < 8; ++i) {
        m_touchSizes[i] = qBound(60, touchSettings.value(QString("gpsp_touch_size_v1_%1").arg(i), 100).toInt(), 160);
        QString key = QString("gpsp_touch_pos_v2_%1").arg(i);
        if (touchSettings.contains(key)) {
            QStringList xy = touchSettings.value(key).toStringList();
            if (xy.size() == 2) m_touchPositions[i] = QPoint(xy[0].toInt(), xy[1].toInt());
        }
    }
    m_settings.iStretch = 0;
    m_settings.iFramebufferScale = 2;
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

    __DEBUG1("creating buffer")
    // Keep the QImage wrapper allocated across frames. Only refresh its
    // view of the emulator framebuffer instead of deleting and recreating
    // the wrapper on every render call.
    const QImage currentFrame((uchar*)g_screenptr,
                              GBA_SCREEN_WIDTH,
                              GBA_SCREEN_HEIGHT,
                              GBA_BYTES_PER_LINE,
                              QImage::Format_RGB16);
    if (m_buf == NULL)
        m_buf = new QImage(currentFrame);
    else
        *m_buf = currentFrame;

    // xBRZ is expensive on the Nokia E6. Keep the exact same xBRZ
    // algorithm and output, but refresh its image on alternate emulated
    // frames. The emulator continues running every frame and the last
    // completed xBRZ image remains visible between refreshes.
    const bool isXbrzFilter = (m_settings.iImageFilter == 7 ||
                               m_settings.iImageFilter == 8);
    const bool skipXbrzFrame = isXbrzFilter &&
                               ((m_xbrzFrameSkipCounter++ & 1) != 0);
    if (!isXbrzFilter)
        m_xbrzFrameSkipCounter = 0;

    // The full 2x EASU + RCAS pipeline is too costly for ARMv6.
    // Use a 1.5x intermediate and refresh it once every eight emulator
    // frames. The cached image is still painted on every frame, so game
    // execution is not forced to wait for a fresh upscale each frame.
    const bool isFsrFilter = (m_settings.iImageFilter == 10);
    const bool skipFsrFrame = isFsrFilter &&
                              ((m_fsrFrameSkipCounter++ & 7) != 0);
    if (!isFsrFilter)
        m_fsrFrameSkipCounter = 0;

    if (!skipXbrzFrame && !skipFsrFrame)
    {
        if (m_settings.iImageFilter == 1)
            m_filteredBuf = m_buf->scaled(GBA_SCREEN_WIDTH * 2,
                                          GBA_SCREEN_HEIGHT * 2,
                                          Qt::IgnoreAspectRatio,
                                          Qt::FastTransformation);
        else if (m_settings.iImageFilter == 2)
            m_filteredBuf = m_buf->scaled(GBA_SCREEN_WIDTH * 2,
                                          GBA_SCREEN_HEIGHT * 2,
                                          Qt::IgnoreAspectRatio,
                                          Qt::SmoothTransformation);
        else if (m_settings.iImageFilter == 3)
            m_filteredBuf = m_buf->scaled(GBA_SCREEN_WIDTH * 4,
                                          GBA_SCREEN_HEIGHT * 4,
                                          Qt::IgnoreAspectRatio,
                                          Qt::SmoothTransformation);
        else if (m_settings.iImageFilter == 4)
            m_filteredBuf = scale2xPixelArt(*m_buf);
        else if (m_settings.iImageFilter == 5)
            m_filteredBuf = scale3xPixelArt(*m_buf);
        else if (m_settings.iImageFilter == 6)
            m_filteredBuf = hq2xOriginal(*m_buf);
        else if (m_settings.iImageFilter == 7)
            xbrzPixelArtReusable(*m_buf, 3, m_xbrzSourceBuf, m_filteredBuf);
        else if (m_settings.iImageFilter == 8)
            xbrzPixelArtReusable(*m_buf, 2, m_xbrzSourceBuf, m_filteredBuf);
        else if (m_settings.iImageFilter == 9)
            m_filteredBuf = super2xSaI(*m_buf);
        else if (m_settings.iImageFilter == 10)
            fsr1CpuUpscaleReusable(*m_buf,
                                   GBA_SCREEN_WIDTH * 3 / 2,
                                   GBA_SCREEN_HEIGHT * 3 / 2,
                                   0.2f,
                                   m_fsrSourceBuf,
                                   m_fsrEasuBuf,
                                   m_filteredBuf);
        else
            m_filteredBuf = QImage();
    }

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

    // Stretch to Fill uses the complete display area without cropping.
    if (m_settings.iStretch == 2)
        return QRect(0, 0, w, h);

    // Framebuffer scale selects the requested output size. If that size is
    // larger than the Nokia E6 display, fit it down proportionally so no
    // part of the game image is clipped or zoom-cropped.
    static const double scales[5] = { 1.0, 1.5, 2.0, 2.6, 3.0 };
    int scaleIndex = qBound(0, m_settings.iFramebufferScale, 4);
    double scale = scales[scaleIndex];
    double aspect = (m_settings.iStretch == 1) ? (4.0 / 3.0) : (3.0 / 2.0);
    double targetW = GBA_SCREEN_HEIGHT * scale * aspect;
    double targetH = GBA_SCREEN_HEIGHT * scale;

    double fit = 1.0;
    if (targetW > w) fit = qMin(fit, (double)w / targetW);
    if (targetH > h) fit = qMin(fit, (double)h / targetH);
    int gw = qMax(1, (int)(targetW * fit + 0.5));
    int gh = qMax(1, (int)(targetH * fit + 0.5));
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
        // None uses smooth interpolation; Nearest Neighbor deliberately keeps
        // pixel edges crisp by disabling pixmap interpolation at final scale.
        // Only legacy Qt smooth-scaling modes use final-stage interpolation.
        // Edge-aware filters retain their generated pixel pattern.
        painter.setRenderHint(QPainter::SmoothPixmapTransform,
                              m_settings.iImageFilter == 0
                              || m_settings.iImageFilter == 2
                              || m_settings.iImageFilter == 3);
        if (m_settings.iImageFilter == 1)
            painter.drawImage(gameRect(), *m_buf);
        else if (!m_filteredBuf.isNull())
            painter.drawImage(gameRect(), m_filteredBuf);
        else
            painter.drawImage(gameRect(), *m_buf);
        painter.setRenderHint(QPainter::SmoothPixmapTransform, false);
        }

    //Draw pad
    painter.save();
    painter.translate(width() / 2, height() / 2);
    painter.scale(m_touchScale / 100.0, m_touchScale / 100.0);
    painter.translate(-width() / 2, -height() / 2);
    painter.drawPixmap(touchItemRect(6), m_tlGraphics);
    painter.drawPixmap(touchItemRect(0).translated(0, offY), m_dpadGraphics);
    painter.drawPixmap(touchItemRect(7).translated(offX, 0), m_trGraphics);
    painter.drawPixmap(touchItemRect(1).translated(offX, offY), m_aGraphics);
    painter.drawPixmap(touchItemRect(2).translated(offX, offY), m_bGraphics);
    painter.drawPixmap(touchItemRect(3), m_menuGraphics);
    painter.drawPixmap(touchItemRect(4).translated(offX, 0), m_startGraphics);
    painter.drawPixmap(touchItemRect(5).translated(offX, 0), m_selectGraphics);
    if (m_layoutEditMode) {
        painter.setPen(QPen(QColor(80, 190, 255), 2, Qt::DashLine));
        for (int i = 0; i < 8; ++i) {
            QRect r = touchItemRect(i);
            if (i == 0) r.translate(0, offY);
            if (i == 1 || i == 2) r.translate(offX, offY);
            if (i == 4 || i == 5 || i == 7) r.translate(offX, 0);
            painter.drawRect(r);
        }
        painter.setPen(Qt::white);
        painter.fillRect(QRect(110, 8, 420, 30), QColor(0, 0, 0, 190));
        painter.drawText(QRect(110, 8, 420, 30), Qt::AlignCenter, tr("Drag buttons to move  |  Backspace: finish"));
    }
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
            for (int i = 0; i < touchPoints.length(); ++i) {
                QTouchEvent::TouchPoint tp = touchPoints[i];
                if (tp.state() != Qt::TouchPointPressed && tp.state() != Qt::TouchPointMoved && tp.state() != Qt::TouchPointStationary) continue;
                const qreal scale = m_touchScale / 100.0;
                const int tx = qRound(width()/2.0 + (tp.pos().x()-width()/2.0)/scale);
                const int ty = qRound(height()/2.0 + (tp.pos().y()-height()/2.0)/scale);
                if (m_layoutEditMode) {
                    if (tp.state() == Qt::TouchPointPressed) {
                        m_dragTouchIndex = -1;
                        for (int n=0; n<8; ++n) {
                            QRect hit = touchItemRect(n);
                            if (n == 0) hit.translate(0, offY);
                            if (n == 1 || n == 2) hit.translate(offX, offY);
                            if (n == 4 || n == 5 || n == 7) hit.translate(offX, 0);
                            if (hit.contains(tx,ty)) { m_dragTouchIndex=n; break; }
                        }
                        m_lastDragPoint=QPoint(tx,ty);
                    } else if (tp.state()==Qt::TouchPointMoved && m_dragTouchIndex>=0) {
                        QPoint delta(tx-m_lastDragPoint.x(),ty-m_lastDragPoint.y());
                        m_touchPositions[m_dragTouchIndex]+=delta;
                        m_lastDragPoint=QPoint(tx,ty);
                        const QRect item = touchItemRect(m_dragTouchIndex);
                        const int itemW = item.width();
                        const int itemH = item.height();

                        // Positions are stored in the original 640x360 layout
                        // coordinate system, while some controls are anchored
                        // to the real screen's right/bottom edge. Clamp their
                        // rendered coordinates against the actual widget size,
                        // then convert back to the stored coordinate system.
                        QPoint anchorOffset(0, 0);
                        if (m_dragTouchIndex == 0 || m_dragTouchIndex == 1
                            || m_dragTouchIndex == 2)
                            anchorOffset.setY(offY);
                        if (m_dragTouchIndex == 1 || m_dragTouchIndex == 2
                            || m_dragTouchIndex == 4 || m_dragTouchIndex == 5
                            || m_dragTouchIndex == 7)
                            anchorOffset.setX(offX);

                        QPoint renderedPos = m_touchPositions[m_dragTouchIndex] + anchorOffset;
                        renderedPos.setX(qBound(0, renderedPos.x(), qMax(0, width() - itemW)));
                        renderedPos.setY(qBound(0, renderedPos.y(), qMax(0, height() - itemH)));
                        m_touchPositions[m_dragTouchIndex] = renderedPos - anchorOffset;
                        repaint();
                    }
                    continue;
                }
                // Translate the touch point into the original local coordinate
                // system for the selected movable control.
                QRect r0 = touchItemRect(0).translated(0, offY);
                QRect r1 = touchItemRect(1).translated(offX, offY);
                QRect r2 = touchItemRect(2).translated(offX, offY);
                QRect r3 = touchItemRect(3);
                QRect r4 = touchItemRect(4).translated(offX, 0);
                QRect r5 = touchItemRect(5).translated(offX, 0);
                QRect r6 = touchItemRect(6);
                QRect r7 = touchItemRect(7).translated(offX, 0);
                if (r0.contains(tx, ty)) {
                    int x = (tx - r0.x()) * DPAD_WIDTH / qMax(1, r0.width());
                    int y = (ty - r0.y()) * DPAD_HEIGHT / qMax(1, r0.height());
                    m_softKeys |= m_dpad->getGpspKeys(x, y + dpad_point.y());
                } else if (r1.contains(tx, ty)) {
                    m_softKeys |= BUTTON_A;
                } else if (r2.contains(tx, ty)) {
                    m_softKeys |= BUTTON_B;
                } else if (r3.contains(tx, ty)) {
                    int x = (tx - r3.x()) * m_menuGraphics.width() / qMax(1, r3.width());
                    int y = (ty - r3.y()) * m_menuGraphics.height() / qMax(1, r3.height());
                    m_softKeys |= m_dpad->getGpspKeys(x, y);
                } else if (r4.contains(tx, ty)) {
                    m_softKeys |= BUTTON_START;
                } else if (r5.contains(tx, ty)) {
                    m_softKeys |= BUTTON_SELECT;
                } else if (r6.contains(tx, ty)) {
                    int x = (tx - r6.x()) * m_tlGraphics.width() / qMax(1, r6.width());
                    int y = (ty - r6.y()) * m_tlGraphics.height() / qMax(1, r6.height());
                    m_softKeys |= m_dpad->getGpspKeys(x, y + MENU_HEIGHT);
                } else if (r7.contains(tx, ty)) {
                    int x = (tx - r7.x()) * m_trGraphics.width() / qMax(1, r7.width());
                    int y = (ty - r7.y()) * m_trGraphics.height() / qMax(1, r7.height());
                    x += (tr_point.x() - BUTTON_LEFT_POS);
                    m_softKeys |= m_rightButtons->getGpspKeys(x, y + MENU_HEIGHT);
                }
            }
            event->accept();
            return true;
        }
        case QEvent::TouchEnd:
        {
            m_softKeys = 0;
            if (m_layoutEditMode && m_dragTouchIndex >= 0) saveTouchLayout();
            m_dragTouchIndex = -1;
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

    bool volumeUp = (event->key() == Qt::Key_VolumeUp);
    bool volumeDown = (event->key() == Qt::Key_VolumeDown);
#ifdef Q_OS_SYMBIAN
    volumeUp = volumeUp || (event->nativeScanCode() == (quint32)EStdKeyIncVolume);
    volumeDown = volumeDown || (event->nativeScanCode() == (quint32)EStdKeyDecVolume);
#endif
    if (volumeUp || volumeDown)
        {
        m_audio->adjustVolume(volumeUp ? 1 : -1);
        event->accept();
        return;
        }

    if ( isMenuKey(event) )
        {
        if ( !event->isAutoRepeat() ) {
            if (m_layoutEditMode) { m_layoutEditMode=false; saveTouchLayout(); repaint(); emit showmenu(); }
            else showAntSnesMenu();
        }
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

    bool volumeKey = (event->key() == Qt::Key_VolumeUp || event->key() == Qt::Key_VolumeDown);
#ifdef Q_OS_SYMBIAN
    volumeKey = volumeKey
        || event->nativeScanCode() == (quint32)EStdKeyIncVolume
        || event->nativeScanCode() == (quint32)EStdKeyDecVolume;
#endif
    if (volumeKey)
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

void gpsp4Qt::resetTouchLayout()
{
    // Restore the original factory positions for all eight independent controls.
    m_touchPositions[0] = dpad_point;
    m_touchPositions[1] = buttons_point + QPoint(108, 4); // A
    m_touchPositions[2] = buttons_point + QPoint(7, 107); // B
    m_touchPositions[3] = menu_point;
    m_touchPositions[4] = start_select_point;             // Start
    m_touchPositions[5] = start_select_point + QPoint(40, 0); // Select
    m_touchPositions[6] = tl_point;
    m_touchPositions[7] = tr_point;

    QSettings settings;
    for (int i = 0; i < 8; ++i) {
        m_touchSizes[i] = 100;
        settings.remove(QString("gpsp_touch_pos_v2_%1").arg(i));
        settings.remove(QString("gpsp_touch_size_v1_%1").arg(i));
    }
    settings.sync();
    repaint();
}

void gpsp4Qt::beginTouchLayoutEdit()
{
    m_layoutEditMode = true;
    m_dragTouchIndex = -1;
    m_softKeys = 0;
    m_hardKeys = 0;
    repaint();
}

QRect gpsp4Qt::touchItemRect(int index) const
{
    QSize base;
    switch(index) {
    case 0: base = QSize(DPAD_WIDTH, DPAD_HEIGHT); break;
    case 1: base = m_aGraphics.size(); break;
    case 2: base = m_bGraphics.size(); break;
    case 3: base = m_menuGraphics.size(); break;
    case 4: base = m_startGraphics.size(); break;
    case 5: base = m_selectGraphics.size(); break;
    case 6: base = m_tlGraphics.size(); break;
    default: base = m_trGraphics.size(); break;
    }
    const int size = qBound(60, m_touchSizes[index], 160);
    return QRect(m_touchPositions[index],
                 QSize(qMax(1, base.width() * size / 100),
                       qMax(1, base.height() * size / 100)));
}

void gpsp4Qt::saveTouchLayout()
{
    QSettings settings;
    for(int i = 0; i < 8; ++i) {
        QStringList xy;
        xy << QString::number(m_touchPositions[i].x()) << QString::number(m_touchPositions[i].y());
        settings.setValue(QString("gpsp_touch_pos_v2_%1").arg(i), xy);
    }
    settings.sync();
}

void gpsp4Qt::updateSettings( TGPSPSettings antSettings )
{
    __DEBUG_IN
    m_settings = antSettings;
    m_xbrzFrameSkipCounter = 0;
    m_touchScale = qBound(70, antSettings.iTouchScale, 130);
    QSettings touchSettings;
    for (int i = 0; i < 8; ++i)
        m_touchSizes[i] = qBound(60, touchSettings.value(QString("gpsp_touch_size_v1_%1").arg(i), 100).toInt(), 160);
    m_dpad->setDpadMode( antSettings.iDpadSettings );
    m_rightButtons->setButtonSettings( antSettings.iButtonSettings );
    m_adaptation->updateSettings( antSettings );
    // Rebuild touchscreen sprites immediately after an overlay-opacity change.
    LoadButtons();
    repaint();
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
    // The original artwork has A at the upper-right and B at the lower-left.
    // Crop each visual key into its own draggable sprite.
    m_aGraphics = m_buttonsGraphics.copy(108, 4, 61, 61);
    m_bGraphics = m_buttonsGraphics.copy(7, 107, 61, 61);
    ApplyTransparency(m_tlGraphics, ":/gfx/tl_button_top.png");
    ApplyTransparency(m_trGraphics, ":/gfx/tr_button_top.png");
    ApplyTransparency(m_startSelectGraphics, ":/gfx/select_start_buttons.png");
    // Split the 80x32 Start/Select artwork into independent 40x32 controls.
    m_startGraphics = m_startSelectGraphics.copy(0, 0, 40, 32);
    m_selectGraphics = m_startSelectGraphics.copy(40, 0, 40, 32);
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
