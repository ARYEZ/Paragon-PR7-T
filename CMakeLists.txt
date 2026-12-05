cmake_minimum_required(VERSION 3.24)

# macOS: build one universal binary for Apple Silicon and Intel Macs.
# These must be set before project().
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures")

project(ParagonX1 VERSION 0.13.2 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

option(PARAGON_BUILD_TESTS "Build the unit tests" ON)

include(cmake/Dependencies.cmake)

juce_add_plugin(ParagonX1
    PRODUCT_NAME             "Paragon PR7-T" # the turntable instrument of the PR7 family: its own name, bundle ID and plugin code, so it installs beside the others
    COMPANY_NAME             "Paragon"
    BUNDLE_ID                "com.paragon.paragonpr7t"
    PLUGIN_MANUFACTURER_CODE Prgn     # four characters, at least one upper case
    PLUGIN_CODE              Pr7t     # four characters, exactly one upper case; never PR7-G's Px1a, PR7-B's Pr7b, PR7-V's Pr7v, PR7-C's Pr7c, PR7-E's Pr7e, PR7-K's Pr7k or PR7-D's Pr7d
    FORMATS                  VST3
    IS_SYNTH                 TRUE     # an instrument: MIDI in, sound out
    NEEDS_MIDI_INPUT         TRUE
    NEEDS_MIDI_OUTPUT        FALSE
    IS_MIDI_EFFECT           FALSE
    VST3_CATEGORIES          Instrument Sampler
    NEEDS_CURL               TRUE     # 0.71.0, GET THE PIANO: HTTPS downloads on Linux (Windows and macOS use their own)
    COPY_PLUGIN_AFTER_BUILD  FALSE)

# Inter (SIL Open Font License, see resources/fonts/OFL-LICENSE.txt), built
# into the plugin so it looks the same on every computer, as in the mockup.
juce_add_binary_data(ParagonX1Fonts
    HEADER_NAME ParagonFonts.h
    NAMESPACE   ParagonFonts
    SOURCES
        resources/fonts/Inter-Regular.ttf
        resources/fonts/Inter-SemiBold.ttf
        resources/fonts/InterDisplay-BlackItalic.ttf)

# THE TURNTABLE's pictures (0.3.0): our own deck in the family's "Tron" look, rendered once in Blender (the deck, the
# deck with its neon brighter, the platter and the arm that the page turns, and where things are). See
# resources/deck/README.md.
juce_add_binary_data(ParagonX1Deck
    HEADER_NAME DeckImages.h
    NAMESPACE   DeckImages
    SOURCES
        resources/deck/deck.jpg
        resources/deck/deck-lit.jpg
        resources/deck/platter.png
        resources/deck/arm.png
        resources/deck/deck.json)

target_sources(ParagonX1
    PRIVATE
        source/Parameters.cpp
        source/RackParameters.cpp
        source/DeckParameters.cpp
        source/ModDestinations.cpp
        source/PluginProcessor.cpp
        source/PluginEditor.cpp
        source/dsp/synth/WaveTables.cpp
        source/dsp/synth/Engine.cpp
        source/dsp/synth/Wavetable.cpp
        source/dsp/synth/Mimic.cpp
        source/dsp/synth/Sfz.cpp
        source/dsp/synth/SfzStreamer.cpp
        source/SampleLibraries.cpp
        # PR7-E's effects, kept for the effects rack (a later stage): built and tested, not yet in the sound.
        source/dsp/dominion/Dominion.cpp
        source/dsp/effects/Compressor.cpp
        source/dsp/effects/MultibandComp.cpp
        source/dsp/effects/Limiter.cpp
        source/dsp/effects/MasterLimiter.cpp
        source/dsp/effects/Loudness.cpp
        source/dsp/effects/Delay.cpp
        source/dsp/effects/Reverb.cpp
        source/dsp/effects/Aeon.cpp
        source/dsp/effects/Modulation.cpp
        source/dsp/effects/LoFi.cpp
        source/dsp/effects/Wah.cpp
        source/dsp/effects/Echoes.cpp
        source/dsp/effects/Crackle.cpp
        source/dsp/effects/Downpour.cpp
        source/dsp/effects/Infernal.cpp
        source/dsp/effects/Afterglow.cpp
        source/dsp/effects/LightTrail.cpp
        source/dsp/effects/BlackHole.cpp
        source/dsp/effects/Dilation.cpp
        source/dsp/effects/Remnant.cpp
        source/dsp/effects/Proximity.cpp
        source/dsp/effects/Haze.cpp
        source/dsp/effects/Spectre.cpp
        source/dsp/effects/Leviathan.cpp
        source/dsp/effects/NuclearSpring.cpp
        source/dsp/effects/LightSpeed.cpp
        source/dsp/effects/Bloom.cpp
        # THE DECK (PR7-T 0.2.0): the turntable.
        source/dsp/deck/Deck.cpp
        source/dsp/deck/DeckMixer.cpp
        source/dsp/deck/LiveTape.cpp
        source/rigs/ScratchDemos.cpp
        source/dsp/effects/Drive.cpp
        source/dsp/effects/Glitch.cpp
        source/dsp/effects/Abyss.cpp
        source/dsp/effects/Chimera.cpp
        source/dsp/effects/Cosmonaut.cpp
        source/dsp/effects/Halo.cpp
        source/dsp/effects/Rabid.cpp
        source/dsp/effects/PitchShifter.cpp
        source/dsp/eq/EqDesign.cpp
        source/dsp/eq/ParametricEq.cpp
        source/dsp/eq/EqMatch.cpp
        source/dsp/eq/EqMatchSession.cpp
        source/rigs/Rig.cpp
        source/rigs/FactoryRigs.cpp
        source/rigs/ExpansionRigs.cpp
        source/rigs/MimicRig.cpp
        source/rigs/CompPresets.cpp
        source/rigs/DominionPresets.cpp
        source/rigs/RigLibrary.cpp
        source/ui/LevelMeter.cpp
        source/ui/Logo.cpp
        source/ui/RigBrowser.cpp
        source/ui/MimicPanel.cpp
        source/MimicRefiner.cpp
        source/ui/Icons.cpp
        source/ui/DockPanels.cpp
        source/ui/SynthControls.cpp
        source/ui/SynthDisplays.cpp
        source/ui/SynthPanels.cpp
        source/ui/PedalBody.cpp
        source/ui/EchoesPage.cpp
        source/ui/CracklePage.cpp
        source/ui/DeckPage.cpp
        source/ui/DeckRack.cpp
        source/ui/DownpourPage.cpp
        source/ui/SiroccoPage.cpp
        source/ui/InfernalPage.cpp
        source/ui/AfterglowPage.cpp
        source/ui/LightTrailPage.cpp
        source/ui/BlackHolePage.cpp
        source/ui/DilationPage.cpp
        source/ui/RemnantPage.cpp
        source/ui/ProximityPage.cpp
        source/ui/HazePage.cpp
        source/ui/SpectrePage.cpp
        source/ui/LeviathanPage.cpp
        source/ui/NuclearSpringPage.cpp
        source/ui/LightSpeedPage.cpp
        source/ui/BloomPage.cpp
        source/ui/SynthFace.cpp
        source/ui/FreeformEditor.cpp
        source/ui/ModPage.cpp
        source/ui/MultiPointEditor.cpp
        source/ui/StepSeqEditor.cpp
        source/ui/TravelPatternEditor.cpp
        source/ui/ModSourceStrip.cpp
        source/ui/ArpPage.cpp
        source/ui/FxPage.cpp
        source/ui/SendPages.cpp
        source/ui/ModFxPages.cpp
        source/ui/InsertPages.cpp
        source/ui/EqPage.cpp
        source/ui/EqDisplay.cpp
        source/ui/EqMatchPanel.cpp
        source/ui/CompPage.cpp
        source/ui/DominionPage.cpp
        source/ui/LimiterPage.cpp
        source/ui/PresetButton.cpp
        source/ui/RackUnit.cpp
        source/ui/RackSpecs.cpp
        source/ui/Footswitch.cpp
        source/ui/LedDisplay.cpp
        source/ui/SpectrumEditor.cpp
        source/ui/MainView.cpp
        source/ui/ParagonLookAndFeel.cpp
        source/ui/Finish.cpp
        source/ui/UpdatePanel.cpp
        source/engine/Updates.cpp)

target_include_directories(ParagonX1 PUBLIC source)

target_compile_definitions(ParagonX1
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_USE_MP3AUDIOFORMAT=0)

target_link_libraries(ParagonX1
    PRIVATE
        ParagonX1Fonts
        ParagonX1Deck
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_warning_flags   # strict warnings for our code only
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags)

if(PARAGON_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()
