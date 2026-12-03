///                                                                           
/// Langulus::Module::FTXUI                                                   
/// Copyright (c) 2023 Dimo Markov <team@langulus.com>                        
/// Part of the Langulus framework, see https://langulus.com                  
///                                                                           
/// SPDX-License-Identifier: GPL-3.0-or-later                                 
///                                                                           
#include "GUIPart.hpp"
#include "GUI.hpp"

#include <Langulus/Annies/Functional/Deepen.hpp>


/// GUI item construction                                                     
///   @param producer the system producer                                     
///   @param descriptor instructions for configuring the item                 
GUIPart::GUIPart(GUISystem const* producer, Neat const& descriptor)
   : Downcastable {this}
   , ProducedFrom {producer, descriptor} {
   VERBOSE_GUI("Initializing...");
   Couple(descriptor);
   VERBOSE_GUI("Initialized");
}

/// First stage destruction
void GUIPart::Teardown() {
   ProducedFrom<GUISystem>::Teardown();
   Things::Part::Teardown();
}

/// React on environmental change                                             
void GUIPart::Refresh() {

}

