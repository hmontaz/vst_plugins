#pragma once

#include <iostream>

struct TestContext
{
    void operator()(bool condition, const char* message)
    {
        if (! condition)
        {
            std::cerr << message << '\n';
            ++failures;
        }
    }

    int failures = 0;
};

void runPluginProcessorTests(TestContext&);
void runPluginEditorTests(TestContext&);
void runEditorColoursTests(TestContext&);
void runChordNamerTests(TestContext&);
void runSoundTests(TestContext&);
