/*****************************************************************************
 * win32_factory.cpp
 *****************************************************************************
 * Copyright (C) 2003 the VideoLAN team
 * $Id$
 *
 * Authors: Cyril Deguet     <asmax@via.ecp.fr>
 *          Olivier Teulière <ipkiss@via.ecp.fr>
 *
 * Modified 2026-12-16 by Materia+ contributors: see CHANGES.md and
 * patches/skins2-materia-plus.diff for the list of changes.
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston MA 02110-1301, USA.
 *****************************************************************************/

#ifdef WIN32_SKINS

#ifdef HAVE_CONFIG_H
# include "config.h"
#endif

#include <windows.h>
#include <winuser.h>
#include <wingdi.h>
#include <tchar.h>
#include <shellapi.h>

#include "win32_factory.hpp"
#include "win32_graphics.hpp"
#include "win32_timer.hpp"
#include "win32_window.hpp"
#include "win32_tooltip.hpp"
#include "win32_popup.hpp"
#include "win32_loop.hpp"
#include "../src/theme.hpp"
#include "../src/window_manager.hpp"
#include "../src/generic_window.hpp"
#include "../commands/cmd_dialogs.hpp"
#include "../commands/cmd_minimize.hpp"
#include "../src/top_window.hpp"
#include "../src/generic_layout.hpp"
#include "../controls/ctrl_move.hpp"
#include "../controls/ctrl_button.hpp"
#include "../utils/position.hpp"
#include "../events/evt_motion.hpp"
#include "../events/evt_leave.hpp"
#include <windowsx.h>
#include <set>
#include <vector>

// Custom message for the notifications of the system tray
#define MY_WM_TRAYACTION (WM_APP + 1)


LRESULT CALLBACK Win32Factory::Win32Proc( HWND hwnd, UINT uMsg,
                                          WPARAM wParam, LPARAM lParam )
{
    // Get pointer to thread info: should only work with the parent window
    intf_thread_t *p_intf = (intf_thread_t *)GetWindowLongPtr( hwnd,
        GWLP_USERDATA );

    // If doesn't exist, treat windows message normally
    if( p_intf == NULL || p_intf->p_sys->p_osFactory == NULL )
    {
        return DefWindowProc( hwnd, uMsg, wParam, lParam );
    }

    Win32Factory *pFactory = (Win32Factory*)Win32Factory::instance( p_intf );
    GenericWindow *pWin = pFactory->m_windowMap[hwnd];

    if( hwnd == pFactory->getParentWindow() )
    {
        if( uMsg == WM_SYSCOMMAND )
        {
            // If closing parent window
            if( (wParam & 0xFFF0) == SC_CLOSE )
            {
                libvlc_Quit( p_intf->obj.libvlc );
                return 0;
            }
            else if( (wParam & 0xFFF0) == SC_MINIMIZE )
            {
                pFactory->minimize();
                return 0;
            }
            else if( (wParam & 0xFFF0) == SC_RESTORE )
            {
                pFactory->restore();
                return 0;
            }
            else
            {
                msg_Dbg( p_intf, "WM_SYSCOMMAND %i", (wParam  & 0xFFF0) );
            }
        }
        // Handle systray notifications
        else if( uMsg == MY_WM_TRAYACTION )
        {
            if( (UINT)lParam == WM_LBUTTONDOWN )
            {
                p_intf->p_sys->p_theme->getWindowManager().raiseAll();
                CmdDlgHidePopupMenu aCmdPopup( p_intf );
                aCmdPopup.execute();
                return 0;
            }
            else if( (UINT)lParam == WM_RBUTTONDOWN )
            {
                CmdDlgShowPopupMenu aCmdPopup( p_intf );
                aCmdPopup.execute();
                return 0;
            }
            else if( (UINT)lParam == WM_LBUTTONDBLCLK )
            {
                CmdRestore aCmdRestore( p_intf );
                aCmdRestore.execute();
                return 0;
            }
        }
    }
    else if( pWin )
    {
        LRESULT result;
        if( pFactory->handleFrameMessage( hwnd, pWin, uMsg, wParam, lParam,
                                          result ) )
            return result;
        Win32Loop* pLoop =
            (Win32Loop*) OSFactory::instance( p_intf )->getOSLoop();
        if( pLoop )
            return pLoop->processEvent( hwnd, uMsg, wParam, lParam );
    }

    // If hwnd does not match any window or message not processed
    return DefWindowProc( hwnd, uMsg, wParam, lParam );
}


BOOL CALLBACK Win32Factory::MonitorEnumProc( HMONITOR hMonitor, HDC hdcMonitor,
                                             LPRECT lprcMonitor, LPARAM dwData )
{
    (void)hdcMonitor; (void)lprcMonitor;
    std::list<HMONITOR>* pList = (std::list<HMONITOR>*)dwData;
    pList->push_back( hMonitor );

    return TRUE;
}

Win32Factory::Win32Factory( intf_thread_t *pIntf ):
    OSFactory( pIntf ), m_hParentWindow( NULL ),
    m_dirSep( "\\" )
{
    // see init()
}


bool Win32Factory::init()
{
    LPCTSTR vlc_name = TEXT("VLC Media Player");
    LPCTSTR vlc_icon = TEXT("VLC_ICON");
    LPCTSTR vlc_class = TEXT("SkinWindowClass");

    // Get instance handle
    m_hInst = GetModuleHandle( NULL );
    if( m_hInst == NULL )
    {
        msg_Err( getIntf(), "Cannot get module handle" );
    }

    // Create window class
    WNDCLASS skinWindowClass;
    skinWindowClass.style = CS_DBLCLKS;
    skinWindowClass.lpfnWndProc = (WNDPROC)Win32Factory::Win32Proc;
    skinWindowClass.lpszClassName = vlc_class;
    skinWindowClass.lpszMenuName = NULL;
    skinWindowClass.cbClsExtra = 0;
    skinWindowClass.cbWndExtra = 0;
    skinWindowClass.hbrBackground = NULL;
    skinWindowClass.hCursor = LoadCursor( NULL, IDC_ARROW );
    skinWindowClass.hIcon = LoadIcon( m_hInst, vlc_icon );
    skinWindowClass.hInstance = m_hInst;

    // Register class and check it
    if( !RegisterClass( &skinWindowClass ) )
    {
        WNDCLASS wndclass;

        // Check why it failed. If it's because the class already exists
        // then fine, otherwise return with an error.
        if( !GetClassInfo( m_hInst, vlc_class, &wndclass ) )
        {
            msg_Err( getIntf(), "cannot register window class" );
            return false;
        }
    }

    // Create Window
    m_hParentWindow = CreateWindowEx( WS_EX_TOOLWINDOW, vlc_class,
        vlc_name, WS_POPUP | WS_SYSMENU | WS_MINIMIZEBOX,
        -200, -200, 0, 0, 0, 0, m_hInst, 0 );
    if( m_hParentWindow == NULL )
    {
        msg_Err( getIntf(), "cannot create parent window" );
        return false;
    }

    // Store with it a pointer to the interface thread
    SetWindowLongPtr( m_hParentWindow, GWLP_USERDATA, (LONG_PTR)getIntf() );

    // We do it this way otherwise CreateWindowEx will fail
    // if WS_EX_LAYERED is not supported
    SetWindowLongPtr( m_hParentWindow, GWL_EXSTYLE,
                      GetWindowLongPtr( m_hParentWindow, GWL_EXSTYLE ) |
                      WS_EX_LAYERED );

    ShowWindow( m_hParentWindow, SW_SHOW );

    // Initialize the systray icon
    m_trayIcon.cbSize = sizeof( NOTIFYICONDATA );
    m_trayIcon.hWnd = m_hParentWindow;
    m_trayIcon.uID = 42;
    m_trayIcon.uFlags = NIF_ICON|NIF_TIP|NIF_MESSAGE;
    m_trayIcon.uCallbackMessage = MY_WM_TRAYACTION;
    m_trayIcon.hIcon = LoadIcon( m_hInst, vlc_icon );
    wcscpy( m_trayIcon.szTip, vlc_name );

    // Show the systray icon if needed
    if( var_InheritBool( getIntf(), "skins2-systray" ) )
    {
        addInTray();
    }

    // Show the task in the task bar if needed
    if( var_InheritBool( getIntf(), "skins2-taskbar" ) )
    {
        addInTaskBar();
    }

    // Initialize the OLE library (for drag & drop)
    OleInitialize( NULL );

    // Initialize the resource path
    char *datadir = config_GetUserDir( VLC_DATA_DIR );
    m_resourcePath.push_back( (std::string)datadir + "\\skins" );
    free( datadir );
    datadir = config_GetDataDir();
    m_resourcePath.push_back( (std::string)datadir + "\\skins" );
    m_resourcePath.push_back( (std::string)datadir + "\\skins2" );
    m_resourcePath.push_back( (std::string)datadir + "\\share\\skins" );
    m_resourcePath.push_back( (std::string)datadir + "\\share\\skins2" );
    free( datadir );

    // Enumerate all monitors available
    EnumDisplayMonitors( NULL, NULL, MonitorEnumProc, (LPARAM)&m_monitorList );
    int num = 0;
    for( std::list<HMONITOR>::iterator it = m_monitorList.begin();
         it != m_monitorList.end(); ++it, num++ )
    {
        MONITORINFO mi;
        mi.cbSize = sizeof( MONITORINFO );
        if( GetMonitorInfo( *it, &mi ) )
        {
            msg_Dbg( getIntf(), "monitor #%i, %ldx%ld at +%ld+%ld", num,
                        mi.rcMonitor.right - mi.rcMonitor.left,
                        mi.rcMonitor.bottom - mi.rcMonitor.top,
                        mi.rcMonitor.left,
                        mi.rcMonitor.top );
        }
    }

    // All went well
    return true;
}


Win32Factory::~Win32Factory()
{
    // Uninitialize the OLE library
    OleUninitialize();

    // Remove the systray icon
    removeFromTray();

    if( m_hParentWindow ) DestroyWindow( m_hParentWindow );
}


OSGraphics *Win32Factory::createOSGraphics( int width, int height )
{
    return new Win32Graphics( getIntf(), width, height );
}


OSLoop *Win32Factory::getOSLoop()
{
    return Win32Loop::instance( getIntf() );
}


void Win32Factory::destroyOSLoop()
{
    Win32Loop::destroy( getIntf() );
}

static bool isFramed( HWND hwnd )
{
    return ( GetWindowLongPtr( hwnd, GWL_STYLE ) & WS_THICKFRAME ) != 0;
}

void Win32Factory::minimize()
{
    /* Make sure no tooltip is visible first */
    getIntf()->p_sys->p_theme->getWindowManager().hideTooltip();

    // Framed windows have their own taskbar button: minimize them
    // natively (with the animation)
    bool done = false;
    for( std::map<HWND, GenericWindow*>::iterator it = m_windowMap.begin();
         it != m_windowMap.end(); ++it )
    {
        if( it->second && isFramed( it->first ) && IsWindowVisible( it->first ) )
        {
            ShowWindow( it->first, SW_MINIMIZE );
            done = true;
        }
    }
    if( !done )
        ShowWindow( m_hParentWindow, SW_MINIMIZE );
}

void Win32Factory::restore()
{
    for( std::map<HWND, GenericWindow*>::iterator it = m_windowMap.begin();
         it != m_windowMap.end(); ++it )
    {
        if( it->second && isFramed( it->first ) && IsIconic( it->first ) )
            ShowWindow( it->first, SW_RESTORE );
    }
    ShowWindow( m_hParentWindow, SW_RESTORE );
}

// --- Qt dialogs opened from the skin -----------------------------------
// They are shown by another thread, which Windows does not allow to take
// the foreground, so they used to open behind the player.
static std::set<HWND> s_dlgBefore;
static int s_dlgTicks = 0;
#define SKINS2_DLG_TIMER 0x5D1A

static BOOL CALLBACK collectQtWindows( HWND h, LPARAM l )
{
    DWORD pid;
    GetWindowThreadProcessId( h, &pid );
    if( pid != GetCurrentProcessId() || !IsWindowVisible( h ) )
        return TRUE;
    WCHAR cls[64];
    if( !GetClassNameW( h, cls, 64 ) || wcsncmp( cls, L"Qt", 2 ) != 0 )
        return TRUE;
    ((std::vector<HWND>*)l)->push_back( h );   // top-to-bottom z-order
    return TRUE;
}

static void CALLBACK raiseDialogTimer( HWND hwnd, UINT, UINT_PTR id, DWORD )
{
    std::vector<HWND> now;
    EnumWindows( collectQtWindows, (LPARAM)&now );
    for( size_t i = 0; i < now.size(); i++ )
    {
        HWND h = now[i];
        if( s_dlgBefore.count( h ) )
            continue;
        LONG_PTR ex = GetWindowLongPtr( h, GWL_EXSTYLE );
        if( ex & ( WS_EX_NOACTIVATE | WS_EX_TOOLWINDOW ) )
            // menus, tooltips: just put them above, don't activate
            SetWindowPos( h, HWND_TOP, 0, 0, 0, 0,
                          SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE );
        else
        {
            SetForegroundWindow( h );
            BringWindowToTop( h );
        }
        KillTimer( hwnd, id );
        return;
    }
    if( --s_dlgTicks <= 0 )
        KillTimer( hwnd, id );
}

void Win32Factory::raiseNewDialogs()
{
    std::vector<HWND> before;
    EnumWindows( collectQtWindows, (LPARAM)&before );
    s_dlgBefore = std::set<HWND>( before.begin(), before.end() );
    s_dlgTicks = 20;   // look for 2 s
    SetTimer( m_hParentWindow, SKINS2_DLG_TIMER, 100, raiseDialogTimer );
}

bool Win32Factory::nativeMaximize( GenericWindow &rWindow, bool maximize )
{
    HWND hwnd = (HWND)rWindow.getOSHandle();
    if( !hwnd || !isFramed( hwnd ) )
        return false;
    ShowWindow( hwnd, maximize ? SW_MAXIMIZE : SW_RESTORE );
    return true;
}

// Sync the skin geometry with the native window
static void syncWindow( HWND hwnd, GenericWindow *pWin )
{
    TopWindow *pTop = dynamic_cast<TopWindow*>( pWin );
    if( !pTop || IsIconic( hwnd ) || !IsWindowVisible( hwnd ) )
        return;
    RECT rc;
    GetClientRect( hwnd, &rc );
    MapWindowPoints( hwnd, NULL, (POINT*)&rc, 2 );
    int w = rc.right - rc.left, h = rc.bottom - rc.top;

    HWND prev = skins2_syncHwnd;
    skins2_syncHwnd = hwnd;
    pTop->syncFromOS( rc.left, rc.top, w, h, IsZoomed( hwnd ) != 0 );
    skins2_syncHwnd = prev;

    // The layout may refuse a size (min/max): put the window back to the
    // size the skin accepted
    if( !IsZoomed( hwnd ) &&
        ( pTop->getWidth() != w || pTop->getHeight() != h ) )
    {
        HWND prev = skins2_syncHwnd;
        skins2_syncHwnd = hwnd;
        SetWindowPos( hwnd, NULL, 0, 0, pTop->getWidth(), pTop->getHeight(),
                      SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE );
        skins2_syncHwnd = prev;
    }
}

bool Win32Factory::handleFrameMessage( HWND hwnd, GenericWindow *pWin,
                                       UINT uMsg, WPARAM wParam,
                                       LPARAM lParam, LRESULT &rResult )
{
    if( !isFramed( hwnd ) )
        return false;
    TopWindow *pTop = dynamic_cast<TopWindow*>( pWin );

    switch( uMsg )
    {
    case WM_NCCALCSIZE:
        if( wParam )
        {
            // No visible frame: the client area is the whole window, or
            // exactly the monitor work area when maximized
            NCCALCSIZE_PARAMS *p = (NCCALCSIZE_PARAMS*)lParam;
            if( IsZoomed( hwnd ) )
            {
                MONITORINFO mi;
                mi.cbSize = sizeof( mi );
                if( GetMonitorInfo( MonitorFromRect( &p->rgrc[0],
                                    MONITOR_DEFAULTTONEAREST ), &mi ) )
                    p->rgrc[0] = mi.rcWork;
            }
            rResult = 0;
            return true;
        }
        return false;

    case WM_NCACTIVATE:
        // Don't let Windows paint a frame on (de)activation
        rResult = DefWindowProc( hwnd, uMsg, wParam, -1 );
        return true;

    case WM_NCHITTEST:
    {
        POINT pt = { GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) };
        RECT rc;
        GetWindowRect( hwnd, &rc );
        if( pt.x < rc.left || pt.x >= rc.right ||
            pt.y < rc.top || pt.y >= rc.bottom )
        {
            rResult = HTNOWHERE;
            return true;
        }
        const GenericLayout *pLayout = pTop ? &pTop->getActiveLayout() : NULL;
        bool resizable = pLayout &&
            ( pLayout->getMinWidth() != pLayout->getMaxWidth() ||
              pLayout->getMinHeight() != pLayout->getMaxHeight() );
        if( resizable && !IsZoomed( hwnd ) )
        {
            UINT dpi = 96;
            HMODULE hUser = GetModuleHandle( TEXT("user32.dll") );
            typedef UINT (WINAPI *GetDpiForWindow_t)( HWND );
            GetDpiForWindow_t pGetDpi = hUser ?
                (GetDpiForWindow_t)GetProcAddress( hUser, "GetDpiForWindow" ) : NULL;
            if( pGetDpi )
                dpi = pGetDpi( hwnd );
            int b = MulDiv( 6, dpi, 96 );
            bool l = pt.x < rc.left + b, r = pt.x >= rc.right - b;
            bool t = pt.y < rc.top + b, bo = pt.y >= rc.bottom - b;
            if( t && l ) { rResult = HTTOPLEFT; return true; }
            if( t && r ) { rResult = HTTOPRIGHT; return true; }
            if( bo && l ) { rResult = HTBOTTOMLEFT; return true; }
            if( bo && r ) { rResult = HTBOTTOMRIGHT; return true; }
            if( l ) { rResult = HTLEFT; return true; }
            if( r ) { rResult = HTRIGHT; return true; }
            if( t ) { rResult = HTTOP; return true; }
            if( bo ) { rResult = HTBOTTOM; return true; }
        }
        rResult = HTCLIENT;
        if( pTop )
        {
            POINT cp = pt;
            ScreenToClient( hwnd, &cp );
            CtrlGeneric *pCtrl = pTop->hitTest( cp.x, cp.y );
            if( dynamic_cast<CtrlMove*>( pCtrl ) )
                rResult = HTCAPTION;
            else if( CtrlButton *pBtn = dynamic_cast<CtrlButton*>( pCtrl ) )
            {
                std::string type = pBtn->getCommand().getType();
                if( type == "maximize" || type == "unmaximize" )
                    rResult = HTMAXBUTTON;   // Windows 11 snap layouts
            }
        }
        return true;
    }

    // The maximize button is reported as HTMAXBUTTON: keep its skin look
    // alive and do the click ourselves
    case WM_NCMOUSEMOVE:
        if( wParam == HTMAXBUTTON )
        {
            POINT pt = { GET_X_LPARAM( lParam ), GET_Y_LPARAM( lParam ) };
            TRACKMOUSEEVENT tme;
            tme.cbSize = sizeof( tme );
            tme.dwFlags = TME_LEAVE | TME_NONCLIENT;
            tme.hwndTrack = hwnd;
            tme.dwHoverTime = 1;
            TrackMouseEvent( &tme );
            EvtMotion evt( getIntf(), pt.x, pt.y );
            pWin->processEvent( evt );
        }
        return false;
    case WM_NCMOUSELEAVE:
    {
        EvtLeave evt( getIntf() );
        pWin->processEvent( evt );
        return false;
    }
    case WM_NCLBUTTONDOWN:
    case WM_NCLBUTTONDBLCLK:
        if( wParam == HTMAXBUTTON )
        {
            rResult = 0;
            return true;
        }
        return false;
    case WM_NCLBUTTONUP:
        if( wParam == HTMAXBUTTON )
        {
            ShowWindow( hwnd, IsZoomed( hwnd ) ? SW_RESTORE : SW_MAXIMIZE );
            rResult = 0;
            return true;
        }
        return false;

    case WM_GETMINMAXINFO:
        if( pTop )
        {
            const GenericLayout &rLayout = pTop->getActiveLayout();
            MINMAXINFO *mmi = (MINMAXINFO*)lParam;
            if( rLayout.getMinWidth() > 0 )
                mmi->ptMinTrackSize.x = rLayout.getMinWidth();
            if( rLayout.getMinHeight() > 0 )
                mmi->ptMinTrackSize.y = rLayout.getMinHeight();
            if( rLayout.getMaxWidth() > 0 && rLayout.getMaxWidth() < 30000 )
                mmi->ptMaxTrackSize.x = rLayout.getMaxWidth();
            if( rLayout.getMaxHeight() > 0 && rLayout.getMaxHeight() < 30000 )
                mmi->ptMaxTrackSize.y = rLayout.getMaxHeight();
            rResult = 0;
            return true;
        }
        return false;

    case WM_WINDOWPOSCHANGED:
    {
        WINDOWPOS *wp = (WINDOWPOS*)lParam;
        if( skins2_syncHwnd != hwnd &&
            ( !( wp->flags & SWP_NOMOVE ) || !( wp->flags & SWP_NOSIZE ) ||
              ( wp->flags & SWP_FRAMECHANGED ) ) )
            syncWindow( hwnd, pWin );
        return false;
    }

    case WM_CLOSE:
        // Alt+F4 / system menu "Close": quit like the skin's close button
        libvlc_Quit( getIntf()->obj.libvlc );
        rResult = 0;
        return true;
    }
    return false;
}

void Win32Factory::addInTray()
{
    Shell_NotifyIcon( NIM_ADD, &m_trayIcon );
}

void Win32Factory::removeFromTray()
{
    Shell_NotifyIcon( NIM_DELETE, &m_trayIcon );
}

void Win32Factory::addInTaskBar()
{
    // The skin windows have their own taskbar buttons now (native frame),
    // so the hidden root window stays out of the taskbar
    removeFromTaskBar();
}

void Win32Factory::removeFromTaskBar()
{
    ShowWindow( m_hParentWindow, SW_HIDE );
    SetWindowLongPtr( m_hParentWindow, GWL_EXSTYLE,
                      WS_EX_LAYERED|WS_EX_TOOLWINDOW );
    ShowWindow( m_hParentWindow, SW_SHOW );
}

OSTimer *Win32Factory::createOSTimer( CmdGeneric &rCmd )
{
    return new Win32Timer( getIntf(), rCmd, m_hParentWindow );
}


OSWindow *Win32Factory::createOSWindow( GenericWindow &rWindow, bool dragDrop,
                                        bool playOnDrop, OSWindow *pParent,
                                        GenericWindow::WindowType_t type )
{
    return new Win32Window( getIntf(), rWindow, m_hInst, m_hParentWindow,
                            dragDrop, playOnDrop, (Win32Window*)pParent, type );
}


OSTooltip *Win32Factory::createOSTooltip()
{
    return new Win32Tooltip( getIntf(), m_hInst, m_hParentWindow );
}


OSPopup *Win32Factory::createOSPopup()
{
    // XXX FIXME: this way of getting the handle really sucks!
    // In fact, the clean way would be to have in Builder::addPopup() a call
    // to pPopup->associateToWindow() (to be written)... but the problem is
    // that there is no way to access the OS-dependent window handle from a
    // GenericWindow (we cannot even access the OSWindow).
    if( m_windowMap.begin() == m_windowMap.end() )
    {
        msg_Err( getIntf(), "no window has been created before the popup!" );
        return NULL;
    }

    return new Win32Popup( getIntf(), m_windowMap.begin()->first );
}


int Win32Factory::getScreenWidth() const
{
    return GetSystemMetrics(SM_CXSCREEN);
}


int Win32Factory::getScreenHeight() const
{
    return GetSystemMetrics(SM_CYSCREEN);
}


void Win32Factory::getMonitorInfo( const GenericWindow &rWindow,
                                   int* p_x, int* p_y,
                                   int* p_width, int* p_height ) const
{
    HWND wnd = (HWND)rWindow.getOSHandle();
    HMONITOR hmon = MonitorFromWindow( wnd, MONITOR_DEFAULTTONEAREST );
    MONITORINFO mi;
    mi.cbSize = sizeof( MONITORINFO );
    if( hmon && GetMonitorInfo( hmon, &mi ) )
    {
        *p_x = mi.rcMonitor.left;
        *p_y = mi.rcMonitor.top;
        *p_width = mi.rcMonitor.right - mi.rcMonitor.left;
        *p_height = mi.rcMonitor.bottom - mi.rcMonitor.top;
    }
    else
    {
        *p_x = 0;
        *p_y = 0;
        *p_width = getScreenWidth();
        *p_height = getScreenHeight();
    }
}


void Win32Factory::getMonitorWorkArea( const GenericWindow &rWindow,
                                       int* p_x, int* p_y,
                                       int* p_width, int* p_height ) const
{
    HWND wnd = (HWND)rWindow.getOSHandle();
    HMONITOR hmon = MonitorFromWindow( wnd, MONITOR_DEFAULTTONEAREST );
    MONITORINFO mi;
    mi.cbSize = sizeof( MONITORINFO );
    if( hmon && GetMonitorInfo( hmon, &mi ) )
    {
        *p_x = mi.rcWork.left;
        *p_y = mi.rcWork.top;
        *p_width = mi.rcWork.right - mi.rcWork.left;
        *p_height = mi.rcWork.bottom - mi.rcWork.top;
    }
    else
        getMonitorInfo( rWindow, p_x, p_y, p_width, p_height );
}


void Win32Factory::getMonitorInfo( int numScreen, int* p_x, int* p_y,
                                   int* p_width, int* p_height ) const
{
    HMONITOR hmon = NULL;
    std::list<HMONITOR>::const_iterator it = m_monitorList.begin();
    for( int i = 0; it != m_monitorList.end(); ++it, i++ )
    {
        if( i == numScreen )
        {
            hmon = *it;
            break;
        }
    }
    MONITORINFO mi;
    mi.cbSize = sizeof( MONITORINFO );
    if( hmon && GetMonitorInfo( hmon, &mi ) )
    {
        *p_x = mi.rcMonitor.left;
        *p_y = mi.rcMonitor.top;
        *p_width = mi.rcMonitor.right - mi.rcMonitor.left;
        *p_height = mi.rcMonitor.bottom - mi.rcMonitor.top;
    }
    else
    {
        *p_x = 0;
        *p_y = 0;
        *p_width = getScreenWidth();
        *p_height = getScreenHeight();
    }
}


SkinsRect Win32Factory::getWorkArea() const
{
    RECT r;
    SystemParametersInfo( SPI_GETWORKAREA, 0, &r, 0 );
    // Fill a Rect object
    return  SkinsRect( r.left, r.top, r.right, r.bottom );
}


void Win32Factory::getMousePos( int &rXPos, int &rYPos ) const
{
    POINT mousePos;
    GetCursorPos( &mousePos );
    rXPos = mousePos.x;
    rYPos = mousePos.y;
}


void Win32Factory::changeCursor( CursorType_t type ) const
{
    LPCTSTR id;
    switch( type )
    {
    default:
    case kDefaultArrow: id = IDC_ARROW;    break;
    case kResizeNWSE:   id = IDC_SIZENWSE; break;
    case kResizeNS:     id = IDC_SIZENS;   break;
    case kResizeWE:     id = IDC_SIZEWE;   break;
    case kResizeNESW:   id = IDC_SIZENESW; break;
    }

    HCURSOR hCurs = LoadCursor( NULL, id );
    SetCursor( hCurs );
}


void Win32Factory::rmDir( const std::string &rPath )
{
    LPWSTR dir_temp = ToWide( rPath.c_str() );
    size_t len = wcslen( dir_temp );

    LPWSTR dir = (wchar_t *)vlc_alloc( len + 2, sizeof (wchar_t) );
    wcsncpy( dir, dir_temp, len + 2);

    SHFILEOPSTRUCTW file_op = {
        NULL,
        FO_DELETE,
        dir,
        NULL,
        FOF_NOCONFIRMATION |
        FOF_NOERRORUI |
        FOF_SILENT,
        false,
        NULL,
        L"" };

     SHFileOperationW(&file_op);

     free(dir_temp);
     free(dir);
}

#endif
