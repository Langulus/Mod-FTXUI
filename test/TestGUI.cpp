///                                                                           
/// Langulus::Module::FTXUI                                                   
/// Copyright (c) 2023 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include <Langulus/CppAPI/UI.hpp>
#include <Langulus/CppAPI/Platform.hpp>
#include <Langulus/Testing.hpp>
#include <Langulus/Allocator.hpp>
#include "../source/Surface.hpp"
#include <iostream>
#include <sstream>

using namespace Langulus;
using Things::Thing;

struct TestImage final : Things::Image {
   using CTTI_Abstract = No;
   using CTTI_Bases = Things::Image;

   TMany<Token> symbols;
   TMany<Math::RGBAf> foreground;
   TMany<Math::RGBAf> background;

   TestImage() : Downcastable {this} {
      Commit(&symbols);
      Commit<Tags::Color>(&foreground);
      Commit<Tags::Color>(&background);
   }
};

SCENARIO("Presenting an ASCII image through FTXUI") {
   TestImage image;
   image.GetView().mWidth = 2;
   image.GetView().mHeight = 1;
   image.symbols << Token {"A"} << Token {"B"};
   image.foreground << Math::RGBAf {Colors::White} << Math::RGBAf {0.25f, 0.5f, 0.75f, 1.0f};
   image.background << Math::RGBAf {Colors::Red} << Math::RGBAf {Colors::Blue};
   ftxui::Surface surface {1, 1};
   REQUIRE(CopyImageToSurface(image, surface));

   auto element = std::make_shared<SurfaceElement>(surface);
   ftxui::Screen screen {2, 1};
   ftxui::Render(screen, element);
   REQUIRE(screen.CellAt(0, 0).character == "A");
   REQUIRE(screen.CellAt(1, 0).character == "B");
   REQUIRE(screen.CellAt(0, 0).background_color == ftxui::Color(255, 0, 0));
   REQUIRE(screen.CellAt(1, 0).background_color == ftxui::Color(0, 0, 255));
   CHECK(screen.CellAt(0, 0).foreground_color == ftxui::Color(255, 255, 255));
   CHECK(screen.CellAt(1, 0).foreground_color == ftxui::Color(63, 127, 191));

   screen.Clear();
   image.symbols[0] = Token {"C"};
   REQUIRE(CopyImageToSurface(image, surface));
   ftxui::Render(screen, element);
   REQUIRE(screen.CellAt(0, 0).character == "C");
   REQUIRE(screen.CellAt(1, 0).character == "B");

   ftxui::Screen smaller {1, 1};
   ftxui::Render(smaller, element);
   REQUIRE(smaller.CellAt(0, 0).character == "C");

   image.GetView().mWidth = 1;
   REQUIRE(CopyImageToSurface(image, surface));
   screen.Clear();
   ftxui::Render(screen, element);
   REQUIRE(screen.CellAt(0, 0).character == "C");
   REQUIRE(screen.CellAt(1, 0).character.empty());

   image.GetView().mWidth = 3;
   REQUIRE_FALSE(CopyImageToSurface(image, surface));
   REQUIRE(surface.dimx() == 1);
}

SCENARIO("Drawing through a FTXUI window") {
   std::ostringstream output;
   struct RedirectOutput {
      std::streambuf* previous;
      explicit RedirectOutput(std::streambuf* buffer) : previous {std::cout.rdbuf(buffer)} {}
      ~RedirectOutput() { std::cout.rdbuf(previous); }
   } redirect {output.rdbuf()};

   auto root = Thing::Root<false>("FTXUI");
   auto windows = root.CreatePart<Things::Window>();
   auto window = windows.As<Things::Window*>();
   REQUIRE(window);
   TestImage image;
   image.GetView().mWidth = 6;
   image.GetView().mHeight = 1;
   for (auto c : {"Q", "Z", "X", "V", "J", "K"}) {
      image.symbols << Token {c};
      image.foreground << Math::RGBAf {Colors::White};
      image.background << Math::RGBAf {Colors::Red};
   }
   output.str({});
   REQUIRE(window->Draw(&image));
   root.Update({});
   REQUIRE(output.str().find("QZXVJK") != std::string::npos);

   output.str({});
   image.symbols[0] = Token {"W"};
   REQUIRE(window->Draw(&image));
   root.Update({});
   REQUIRE(output.str().find("WZXVJK") != std::string::npos);

   image.GetView().mWidth = 7;
   REQUIRE_FALSE(window->Draw(&image));
}

SCENARIO("GUI creation") {
   static MemoryState memoryState;
   
   GIVEN("Init and shutdown cycles") {
      for (int repeat = 0; repeat != 10; ++repeat) {
         // Create root entity                                          
         auto root = Thing::Root<false>("FTXUI");

         WHEN("The GUI system is created via abstractions") {
            auto gui = root.CreatePart<Things::UISystem>();

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(gui.GetCount() == 1);
            REQUIRE(gui.CastsTo<Things::UISystem>(1));
            REQUIRE(gui.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);
         }

      #if LANGULUS_FEATURE(MANAGED_REFLECTION)
         WHEN("The GUI system is created via its concrete token") {
            auto gui = root.CreatePartToken("GUISystem");

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(gui.GetCount() == 1);
            REQUIRE(gui.CastsTo<Things::UISystem>(1));
            REQUIRE(gui.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);
         }

         WHEN("The GUI system is created via its abstract token") {
            auto gui = root.CreatePartToken("Things::UISystem");

            // Update once                                              
            root.Update({});
            root.DumpHierarchy();

            REQUIRE(gui.GetCount() == 1);
            REQUIRE(gui.CastsTo<Things::UISystem>(1));
            REQUIRE(gui.IsSparse());
            REQUIRE(root.GetParts().GetCount() == 1);
         }
      #endif

      }
      REQUIRE(memoryState.Assert());
      REQUIRE_FALSE(Allocator::CollectGarbage());
   }
}

