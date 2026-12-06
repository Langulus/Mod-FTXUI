///                                                                           
/// Langulus::Module::FTXUI                                                   
/// Copyright (c) 2023 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "GUISystem.hpp"
#include "GUI.hpp"
#include "Surface.hpp"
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
   , mScreen      {ftxui::ScreenInteractive::Fullscreen()} {
   VERBOSE_GUI("Initializing...");

   // Create the main loop                                              
   try {
      // Create the loop and immediately yield, so that we get proper   
      // screen size and other parameters                               
      mLoop = new ftxui::Loop(&mScreen, ftxui::Renderer([&] {
         LglsProfile();
         return std::make_shared<SurfaceElement>(mBackbuffer);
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
   if (image and CopyImageToSurface(**image, mBackbuffer))
      return true;
   Logger::Error(this, "Unable to draw image: missing or invalid ASCII pixel data");
   return false;
}
