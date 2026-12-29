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

#ifndef P1__SIDEBAR_PANEL_HPP
#define P1__SIDEBAR_PANEL_HPP

#ifdef WITH_GUI

#include <wx/wx.h>

#include <functional>

class SidebarPanel : public wxPanel
{
public:
    explicit SidebarPanel(wxWindow* parent, int width = 96);

    void SetTitle(const wxString& title);
    wxButton* AddButton(const wxString& label, std::function<void()> onClick, bool enabled = true);
    void ClearButtons();

private:
    wxBitmap LoadScaledLogo(int maxWidth, int maxHeight) const;

    wxBoxSizer* m_sizer = nullptr;
    wxBoxSizer* m_buttonSizer = nullptr;
    wxStaticText* m_titleLabel = nullptr;
};

#endif // WITH_GUI

#endif // P1__SIDEBAR_PANEL_HPP
