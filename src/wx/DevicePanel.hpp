/*
 * palera1n - https://palera.in
 *
 * Copyright (C) 2026 palera1n team
 *
 * SPDX-License-Identifier: MIT
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 *
 */

#ifndef P1__DEVICE_PANEL_HPP
#define P1__DEVICE_PANEL_HPP

#include <wx/wx.h>
#include <wx/version.h>

#include "../events/event.hpp"

// bullshit
#if defined(__linux__)
# if wxCHECK_VERSION(3, 3, 2)
#  define PALERAIN_ST_WRAP wxST_WRAP
# else
#  define PALERAIN_ST_WRAP wxSP_WRAP
# endif
#else
# define PALERAIN_ST_WRAP wxST_WRAP
#endif

class MainFrame;
class DevicePanel : public wxPanel
{
public:
    DevicePanel(MainFrame* frame, wxWindow* parent)
        : wxPanel(parent),
          m_frame(frame)
    {
    }

    virtual void SetDeviceState(const DeviceState& state)
    {
        m_deviceState = state;
    }

    virtual void OnShow(wxShowEvent& event)
    {
        event.Skip();
    }
protected:
    MainFrame* GetMainFrame() const
    {
        return m_frame;
    }

    const DeviceState& GetDeviceState() const
    {
        return m_deviceState;
    }
private:
    MainFrame* m_frame;
    DeviceState m_deviceState;
};

#endif // P1__DEVICE_PANEL_HPP
