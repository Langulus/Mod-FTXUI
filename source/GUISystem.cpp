///                                                                           
/// Langulus::Module::FTXUI                                                   
/// Copyright (c) 2023 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "GUISystem.hpp"
#include "GUI.hpp"
#include <Langulus/Math/Color.hpp>
#include <Langulus/Profiler.hpp>
#include <ftxui/screen/color.hpp>

#include <Langulus/Annies/Functional/Compare.hpp>


/// GUI system construction                                                   
///   @param producer the system producer                                     
///   @param descriptor instructions for configuring the GUI                  
GUISystem::GUISystem(GUI const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor}
   , mScreen      {ftxui::ScreenInteractive::Fullscreen()}
   , mBackbuffer  {mScreen/*1, 1*/} {
   VERBOSE_GUI("Initializing...");

   // Create the main loop                                              
   try {
      // Create the loop and immediately yield, so that we get proper   
      // screen size and other parameters                               
      mLoop = new ftxui::Loop(&mScreen, ftxui::Renderer([&] {
         LglsProfile();
         return ftxui::text("test");
         //return {};// Surface(&mBackbuffer) | flex;
      }) | ftxui::CatchEvent([&](ftxui::Event /*event*/) -> bool {
         //if (event.is_mouse())
            //Logger::Special("mouse event"); //this works, but useful only for keyboard
         return false;
      }));

      mLoop->RunOnce();
   }
   catch (const std::exception& e) {
      Logger::Error(this, "Unable to create FTXUI main loop: ", e.what());
      throw;
   }

   Couple(descriptor);
   VERBOSE_GUI("Initialized");
}

/// Shutdown the module                                                       
GUISystem::~GUISystem() {
   if (mEditor)
      delete mEditor;
   if (mLoop)
      delete mLoop;
}

/// First stage destruction                                                   
void GUISystem::Teardown() {
   mItems.Teardown();
   if (mEditor)
      mEditor->Teardown();
   ProducedFrom<GUI>::Teardown();
   Things::Part::Teardown();
}

/// Produce GUI elements in the system                                        
///   @param verb creation verb to satisfy                                    
void GUISystem::Create(Verb& verb) {
   mItems.Create(this, verb);
}

/// System update routine                                                     
///   @param deltaTime time between updates                                   
///   @return false if the system has been terminated by user request         
bool GUISystem::Update(Time /*deltaTime*/) {
   LglsProfile();
   if (mLoop and mLoop->HasQuitted())
      return false;

   // Update all UI elements                                            
   //for (auto& item : mItems)
   //   item.Update(deltaTime);

   // Yield FTXUI                                                       
   mScreen.PostEvent(ftxui::Event::Custom);
   mLoop->RunOnce();
   return true;
}

/// React on environmental change                                             
void GUISystem::Refresh() {

}

/// Get console window's handle                                               
///   @return the handle                                                      
void* GUISystem::GetNativeHandle() const noexcept {
   // No use for a console window handle                                
   return nullptr;
}

/// Get the console window size, in characters                                
///   @return the size of the console window, in characters                   
auto GUISystem::GetSize() const noexcept -> Scale2 {
   return {mScreen.dimx(), mScreen.dimy()};
}

/// Check if console window is minimized                                      
///   @return always false                                                    
bool GUISystem::IsMinimized() const noexcept {
   // Always assume console window is not minimized                     
   return false;
}

/// Draw an image, interpreting it as console output                          
///   @param image the image to interpret to console output                   
///   @return true if interpretation was a success                            
bool GUISystem::Draw(Ref<Things::Image> const& image) const {
   LglsProfile();
   auto colorData = image->GetDataList<Tags::Color>();
   auto additionalData = image->GetDataList();
   //using RGB = Math::RGB;
   //using Style = Logger::Emphasis;

   if (image->GetView().mWidth  != static_cast<uint32_t>(mBackbuffer.dimx())
   or  image->GetView().mHeight != static_cast<uint32_t>(mBackbuffer.dimy())) {
      mBackbuffer = ftxui::Surface {
         static_cast<int>(image->GetView().mWidth ),
         static_cast<int>(image->GetView().mHeight)
      };
   }

   if (colorData and *colorData and additionalData and *additionalData) {
      try {
         // A fully fledged ASCII image                                 
         // First color container is the foreground color array         
         //auto const& fgColor = (*colorData)[0].As<TMany<Math::RGBAf>>();
         //auto fgColor_raw = fgColor.GetRaw();

         // Second color container is the background color array        
         auto const& bgColor = (*colorData)[1].As<TMany<Math::RGBAf>>();
         auto bgColor_raw = bgColor.GetRaw();

         // Character data per pixel                                    
         auto const& symbols = (*additionalData)[0].As<TMany<::std::string_view>>();
         auto symbols_raw = symbols.GetRaw();

         // VT100 emphasis per pixel                                    
         //auto const& styles  = (*additionalData)[1].As<TMany<Style>>();
         //auto styles_raw = styles.GetRaw();

         // Build an ftxui::Image                                       
         auto p = reinterpret_cast<ftxuisurf&>(mBackbuffer).get_pixels().data();
         for (uint32_t y = 0; y < image->GetView().mHeight; ++y) {
            for (uint32_t x = 0; x < image->GetView().mWidth; ++x) {
               p->background_color = ftxui::Color {
                  static_cast<uint8_t>(bgColor_raw->r * 255),
                  static_cast<uint8_t>(bgColor_raw->g * 255),
                  static_cast<uint8_t>(bgColor_raw->b * 255)
               };

               auto fg = static_cast<uint8_t>(255 - (bgColor_raw->r * 0.299 + bgColor_raw->g * 0.587 + bgColor_raw->b * 0.114) * 255);
               if (fg >= 100 and fg <= 156) fg -= 100;
               p->foreground_color = ftxui::Color {fg, fg, fg};

               p->character = *symbols_raw;
               //p->grapheme = *symbols_raw;
               //p->style.background_color = Color {static_cast<uint8_t>(bgColor_raw->r * 255), 0, 0};
               //p->style.foreground_color = Color {static_cast<uint8_t>(fgColor_raw->r * 255), static_cast<uint8_t>(fgColor_raw->g * 255), static_cast<uint8_t>(fgColor_raw->b * 255)};

               /*auto& style = *styles_raw;
               p->style.blink = style & Style::Blink;
               p->style.bold = style & Style::Bold;
               p->style.dim = style & Style::Faint;
               p->style.italic = style & Style::Italic;
               p->style.inverted = style & Style::Reverse;
               p->style.underlined = style & Style::Underline;
               p->style.underlined_double = false;
               p->style.strikethrough = style & Style::Strike;
               p->style.automerge = false;*/

               //++fgColor_raw;
               ++bgColor_raw;
               ++symbols_raw;
               //++ps;
               ++p;
               //++styles_raw;
            }
         }

         return true;
      }
      catch (...) {}
   }
   
   /*if (colorData and *colorData) {
      try {
         // Only color data available                                   
         auto const& c = (*colorData)[0].As<TMany<Math::RGBAf>>(0);
         auto c_raw = c.GetRaw();

         // Build an ftxui::Image                                       
         auto p = mBackbuffer.get_pixels().data();
         for (uint32_t y = 0; y < image.GetView().mHeight; ++y) {
            for (uint32_t x = 0; x < image.GetView().mWidth; ++x) {
               p->grapheme = ' ';
               p->style.background_color = Color {static_cast<uint8_t>(c_raw->r * 255), static_cast<uint8_t>(c_raw->g * 255), static_cast<uint8_t>(c_raw->b * 255)};
               p->style.foreground_color = p->style.background_color;

               p->style.blink = false;
               p->style.bold = false;
               p->style.dim = false;
               p->style.italic = false;
               p->style.inverted = false;
               p->style.underlined = false;
               p->style.underlined_double = false;
               p->style.strikethrough = false;
               p->style.automerge = false;

               ++c_raw;
               ++p;
            }
         }

         return true;
      }
      catch (...) {}
   }*/

   return true;
}
