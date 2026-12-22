#include "CommonUtilities.pch.h"
#include "FileWatcher.h"
#include "../Logger.h"

template<typename T>
void EraseIfExists(T& aContainer, const std::string& aKey)
{
    auto it = aContainer.find(aKey);
    if (it != aContainer.end())
    {
        aContainer.erase(it);
    }
}

/*
Need a rewrite... the adding of files is risk of dead locking 
*/

FileWatcher::FileWatcher():myDelay(500),myIsRunning(false)
{
}
FileWatcher::~FileWatcher()
{
    StopWatch();
}

FileWatcher& FileWatcher::Get()
{
    static FileWatcher fw;
    return fw;
}

void FileWatcher::StartWatch()
{

    if (myThread.has_value())
    {
        return;
    }
    myThread.emplace([this]() { Run(); });
}

void FileWatcher::StopWatch()
{
    myIsRunning = false;
    if (myThread.has_value())
    {
        myThread.value().join();
        myThread.reset();
    }
}

void FileWatcher::Run()
{
    if (myIsRunning) return;
    myIsRunning = true;
    while (myIsRunning)
    {
        // Wait for "delay" milliseconds
        std::this_thread::sleep_for(myDelay);
        
        {
            std::lock_guard<std::mutex> addGuard(myAddMutex); //dont add stuff while we do stuff?
          //  LOG("FileWatcher::Run() has myAddMutex... (1)");
            auto it = myPaths.begin();
            while (it != myPaths.end())
            {
                std::lock_guard<std::mutex> guard(myMutex); //lock each iteration is "slow" but we can "interupt" at anytime and this is on a separate thread anyway
             //   LOG("FileWatcher::Run() has myMutex... (1)");
                if (!std::filesystem::exists(it->first))
                {
                    myEventQueue.emplace_back(it->first, FileEventType::Deleted);
                    myNonExistingPaths.insert(it->first);
                    it = myPaths.erase(it);
                }
                else
                {
                    auto current_file_last_write_time = std::filesystem::last_write_time(it->first);
                    if (it->second != current_file_last_write_time)
                    {
                        it->second = current_file_last_write_time;
                        myEventQueue.emplace_back(it->first, FileEventType::Changed);
                    }
                    it++;
                }
            }
        }

        {
            std::lock_guard<std::mutex> addGuard(myAddMutex); //dont add stuff while we do stuff?
          //  LOG("FileWatcher::Run() has myAddMutex... (2)");
            auto it = myNonExistingPaths.begin();
            while (it != myNonExistingPaths.end())
            {
                std::lock_guard<std::mutex> guard(myMutex);
           //     LOG("FileWatcher::Run() has myMutex... (2)");
           //     LOG("ths non existing...{}",*it);
                if (std::filesystem::exists(*it))
                {
                    myEventQueue.emplace_back(*it, FileEventType::Added);
                    auto current_file_last_write_time = std::filesystem::last_write_time(*it);
                    myPaths.insert({ *it, current_file_last_write_time });
                    it = myNonExistingPaths.erase(it);
                }
                else
                {
                    it++;
                }
            }
        }


    }

    LOG("FileWatcher::Run() has stopped...");
}

void FileWatcher::SyncEvents()
{
    std::vector<FileEvent> eventsToSync;
    {
        std::lock_guard<std::mutex> guard(myMutex);
        eventsToSync.swap(myEventQueue);
    }
 //   LOG("FileWatcher::SyncEvents() has myMutex...");
    for (const auto& fileEvent : eventsToSync)
    {
        //this might cause issues because we dont lock myAddMutex 
        //and myCallbacks is modified when adding/removing
        //will be a non-issue if add/remove is done on same thread as sync
        //how to solve? copy the callback to be in the fileEvent??

        myCallbacks.at(fileEvent.filePath)(fileEvent.filePath, fileEvent.type); 
        
        
        //add filtering so you subscribe to only Changed or so?
        
        switch (fileEvent.type)
        {
        case FileEventType::Changed:
            LOG("FileWatcher::SyncEvents Changed Event to {}", fileEvent.filePath);
            break;
        case FileEventType::Added:
            LOG("FileWatcher::SyncEvents Added Event to {}", fileEvent.filePath);
            break;
        case FileEventType::Deleted:
            LOG("FileWatcher::SyncEvents Deleted Event to {}", fileEvent.filePath);
            break;
        default:
            break;
        }
       
    }
}

void FileWatcher::AddFile(const std::string& aFilePath, CallbackFunk aCallback)
{
    // LOG("FileWatcher::AddFile {}", aFilePath);

    if (std::filesystem::is_directory(aFilePath))
    {
        for (const auto& entry : std::filesystem::directory_iterator(aFilePath))
        {
            AddFile(entry.path().string(), aCallback);
        }
    }
    else 
    {
        std::lock_guard<std::mutex> addGuard(myAddMutex);
    //    LOG("FileWatcher::AddFile() has myAddMutex... ");
        if (std::filesystem::exists(aFilePath))
        {
            auto current_file_last_write_time = std::filesystem::last_write_time(aFilePath);
            myPaths.insert({ aFilePath, current_file_last_write_time });
        }
        else
        {
            myNonExistingPaths.insert( aFilePath );
        }
        myCallbacks.insert({ aFilePath, aCallback });
    }
}

void FileWatcher::RemoveFile(const std::string& aFilePath)
{
    std::lock_guard<std::mutex> addGuard(myAddMutex);
    EraseIfExists(myPaths, aFilePath);
    EraseIfExists(myNonExistingPaths, aFilePath);
    EraseIfExists(myCallbacks, aFilePath);

}

