///
/// Langulus::Module::FTXUI
/// Copyright (c) 2023 Dimo Markov <team@langulus.com>
/// Part of the Langulus framework, see https://langulus.com
///
/// SPDX-License-Identifier: GPL-3.0-or-later
///
#pragma once
#include <Langulus/CppAPI/Image.hpp>
#include <ftxui/dom/node.hpp>
#include <ftxui/screen/surface.hpp>
#include <algorithm>
#include <limits>

namespace {
   class SurfaceElement final : public ftxui::Node {
      ftxui::Surface const& mSurface;

   public:
      explicit SurfaceElement(ftxui::Surface const& surface) : mSurface {surface} {}

      void ComputeRequirement() override {
         requirement_.min_x = mSurface.dimx();
         requirement_.min_y = mSurface.dimy();
      }

      void Render(ftxui::Screen& screen) override {
         const auto bounds = ftxui::Box::Intersection(box_, screen.stencil);
         for (int y = bounds.y_min; y <= bounds.y_max; ++y)
            for (int x = bounds.x_min; x <= bounds.x_max; ++x)
               if (x - box_.x_min < mSurface.dimx() and y - box_.y_min < mSurface.dimy())
                  screen.CellAt(x, y) = mSurface.CellAt(x - box_.x_min, y - box_.y_min);
      }
   };

   bool CopyImageToSurface(Langulus::Things::Image const& image, ftxui::Surface& surface) {
      using namespace Langulus;
      const auto& view = image.GetView();
      if (not view.mWidth or not view.mHeight
      or view.mWidth > static_cast<uint32_t>(std::numeric_limits<int>::max())
      or view.mHeight > static_cast<uint32_t>(std::numeric_limits<int>::max()))
         return false;

      const auto colors = image.GetDataList<Tags::Color>();
      const auto data = image.GetDataList();
      if (not colors or colors->GetCount() < 2 or not data or data->GetCount() < 1)
         return false;

      const auto& bg = (*colors)[1].As<TMany<Math::RGBAf>>();
      const auto& symbols = (*data)[0].As<TMany<std::string_view>>();
      const size_t count = static_cast<size_t>(view.mWidth) * view.mHeight;
      if (bg.GetCount() < count or symbols.GetCount() < count)
         return false;

      const int width = static_cast<int>(view.mWidth);
      const int height = static_cast<int>(view.mHeight);
      if (surface.dimx() != width or surface.dimy() != height)
         surface = ftxui::Surface {width, height};

      size_t index = 0;
      for (int y = 0; y < height; ++y) {
         for (int x = 0; x < width; ++x, ++index) {
            const auto& color = bg[index];
            auto& cell = surface.CellAt(x, y);
            cell.background_color = ftxui::Color {
               static_cast<uint8_t>(color.r * 255),
               static_cast<uint8_t>(color.g * 255),
               static_cast<uint8_t>(color.b * 255)
            };
            auto fg = static_cast<uint8_t>(
               255 - (color.r * 0.299 + color.g * 0.587 + color.b * 0.114) * 255
            );
            if (fg >= 100 and fg <= 156)
               fg -= 100;
            cell.foreground_color = ftxui::Color {fg, fg, fg};
            cell.character = symbols[index];
         }
      }
      return true;
   }
}
