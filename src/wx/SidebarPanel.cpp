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

#ifdef WITH_GUI

#include "SidebarPanel.hpp"

#include <wx/mstream.h>
#include <wx/image.h>
#include <wx/bitmap.h>

#include "../gen/embedded/logo.h"

SidebarPanel::SidebarPanel(wxWindow* parent, int width)
    : wxPanel(parent, wxID_ANY, wxDefaultPosition, wxSize(width, -1))
{
    SetMinSize(wxSize(width, -1));

    m_sizer = new wxBoxSizer(wxVERTICAL);

    const int logoSize = width - 18;
    wxBitmap bmp = LoadScaledLogo(logoSize, logoSize);

    auto* logo = new wxStaticBitmap(this, wxID_ANY, bmp);
    m_titleLabel = new wxStaticText(this, wxID_ANY, "");

    m_buttonSizer = new wxBoxSizer(wxVERTICAL);

    m_sizer->Add(logo, 0, wxALIGN_CENTER_HORIZONTAL | wxTOP | wxLEFT | wxRIGHT, 10);
    m_sizer->Add(m_titleLabel, 0, wxALIGN_CENTER_HORIZONTAL | wxTOP | wxLEFT | wxRIGHT, 5);
    m_sizer->AddStretchSpacer();
    m_sizer->Add(m_buttonSizer, 0, wxEXPAND | wxBOTTOM, 0);

    SetSizer(m_sizer);
}

void SidebarPanel::SetTitle(const wxString& title)
{
    if (!m_titleLabel)
        return;

    m_titleLabel->SetLabel(title);
    Layout();
}

wxButton* SidebarPanel::AddButton(const wxString& label, std::function<void()> onClick, bool enabled)
{
    auto* btn = new wxButton(this, wxID_ANY, label);
    btn->Enable(enabled);

    if (onClick)
    {
        btn->Bind(wxEVT_BUTTON, [onClick](wxCommandEvent&) {
            onClick();
        });
    }

    m_buttonSizer->Add(btn, 0, wxEXPAND | wxLEFT | wxRIGHT | wxBOTTOM, 10);
    Layout();
    return btn;
}

void SidebarPanel::ClearButtons()
{
    m_buttonSizer->Clear(true);
    Layout();
}

wxBitmap SidebarPanel::LoadScaledLogo(int maxWidth, int maxHeight) const
{
    wxMemoryInputStream stream(embedded_logo_png, embedded_logo_png_len);
    wxImage img(stream, wxBITMAP_TYPE_PNG);

    if (!img.IsOk())
        return wxNullBitmap;

    int w = img.GetWidth();
    int h = img.GetHeight();

    if (w > maxWidth || h > maxHeight)
    {
        double scaleW = static_cast<double>(maxWidth) / w;
        double scaleH = static_cast<double>(maxHeight) / h;
        double scale = scaleW < scaleH ? scaleW : scaleH;

        int newW = static_cast<int>(w * scale);
        int newH = static_cast<int>(h * scale);
        if (newW < 1) newW = 1;
        if (newH < 1) newH = 1;

        img.Rescale(newW, newH, wxIMAGE_QUALITY_HIGH);
    }

    return wxBitmap(img);
}

#endif
