#include <iostream>
#include <Game.h>
#include <Config/Config.h>

int main(int argc, char** argv)
{

        Logger* logger = new Logger("LogFile.txt");
        logger->SetLogVerbosityFile(LogVerbosity::Verbose);
        Config::GetArgsParser().AddOption("-lv");
        Config::GetArgsParser().AddFlag("-fac");
        Config::GetArgsParser().Parse(argc, argv);

        EngineDesc engineDesc;
        engineDesc.title = "Pirates of the Crabien (Approved By God)";

        if(NDEBUG)
        {
            engineDesc.width = 0;
            engineDesc.height = 0;
            engineDesc.fullscreen = true;
        }

        Engine engine;

        Game* game = new Game();
        if (engine.Init(engineDesc, game))
        {
            engine.Run();
        }
        logger->Shutdown();
        delete logger;

}
