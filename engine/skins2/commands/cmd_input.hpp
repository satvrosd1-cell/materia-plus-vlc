/*****************************************************************************
 * cmd_input.hpp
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

#ifndef CMD_INPUT_HPP
#define CMD_INPUT_HPP

#include "cmd_generic.hpp"

/// Commands to control the input
DEFINE_COMMAND( Play, "play" )
DEFINE_COMMAND( Pause, "pause" )
DEFINE_COMMAND( Stop, "stop" )
DEFINE_COMMAND( Slower, "slower" )
DEFINE_COMMAND( Faster, "faster" )
DEFINE_COMMAND( Mute, "mute" )
DEFINE_COMMAND( VolumeUp, "volume up" )
DEFINE_COMMAND( VolumeDown, "volume down" )

/// Seek relative to the current position (in seconds, may be negative)
class CmdSeek: public CmdGeneric
{
public:
    CmdSeek( intf_thread_t *pIntf, int seconds ):
        CmdGeneric( pIntf ), m_seconds( seconds ) { }
    virtual ~CmdSeek() { }
    virtual void execute();
    virtual std::string getType() const { return "seek"; }
private:
    int m_seconds;
};

/// Trigger a VLC hotkey action (e.g. "jump+short", "audio-track")
class CmdHotkey: public CmdGeneric
{
public:
    CmdHotkey( intf_thread_t *pIntf, int actionId ):
        CmdGeneric( pIntf ), m_actionId( actionId ) { }
    virtual ~CmdHotkey() { }
    virtual void execute();
    virtual std::string getType() const { return "hotkey"; }
private:
    int m_actionId;
};

class VarBoolImpl;
/// Set / unset / toggle a skin-defined boolean variable
class CmdSetUserVar: public CmdGeneric
{
public:
    enum Mode_t { kSet, kUnset, kToggle };
    CmdSetUserVar( intf_thread_t *pIntf, VarBoolImpl &rVar, Mode_t mode ):
        CmdGeneric( pIntf ), m_rVar( rVar ), m_mode( mode ) { }
    virtual ~CmdSetUserVar() { }
    virtual void execute();
    virtual std::string getType() const { return "set user var"; }
private:
    VarBoolImpl &m_rVar;
    Mode_t m_mode;
};


#endif
