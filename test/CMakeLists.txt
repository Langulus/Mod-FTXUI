file(GLOB_RECURSE
	LANGULUS_MOD_FTXUI_TEST_SOURCES 
	LIST_DIRECTORIES FALSE CONFIGURE_DEPENDS
	*.cpp
)

add_langulus_test(LangulusModFTXUITest
	SOURCES			${LANGULUS_MOD_FTXUI_TEST_SOURCES}
	LIBRARIES		Langulus
					ftxui::dom
					ftxui::screen
					$<$<NOT:$<BOOL:${WIN32}>>:pthread>
	DEPENDENCIES    LangulusModFTXUI
)