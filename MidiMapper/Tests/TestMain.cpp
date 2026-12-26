#include "TestSupport.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <string>

int main(int argc, char* argv[])
{
    juce::ScopedJuceInitialiser_GUI gui;
    TestContext check;
    const std::string suite = argc > 1 ? argv[1] : "";
    if (suite.empty() || suite == "processor")
        runPluginProcessorTests(check);
    if (suite.empty() || suite == "editor")
        runPluginEditorTests(check);
    if (suite.empty() || suite == "colours")
        runEditorColoursTests(check);
    if (suite.empty() || suite == "chord")
        runChordNamerTests(check);
    if (suite.empty() || suite == "sound")
        runSoundTests(check);
    if (! suite.empty() && suite != "processor" && suite != "editor" && suite != "colours" && suite != "chord"
        && suite != "sound")
    {
        std::cerr << "Unknown test suite: " << suite << '\n';
        return 1;
    }
    return check.failures == 0 ? 0 : 1;
}
