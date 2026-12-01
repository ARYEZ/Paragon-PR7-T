#include <catch2/catch_session.hpp>
#include <juce_events/juce_events.h>

#include "ui/UpdatePanel.h"

int main (int argc, char* argv[])
{
    // JUCE classes such as AudioProcessorValueTreeState expect the message
    // manager to exist, as it does inside a real host.
    const juce::ScopedJuceInitialiser_GUI juceInitialiser;
    // 0.13.0: no editor in a test reads the settings file for updates or asks GitHub on its own.
    UpdatePanel::active = false;
    return Catch::Session().run (argc, argv);
}
