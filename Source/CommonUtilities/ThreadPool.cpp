#include "CommonUtilities.pch.h"
#include "ThreadPool.h"



ThreadPool::~ThreadPool()
{
    ExitInternal();
}

bool ThreadPool::Init(int aNumThreads)
{
    return Get().InitInternal(aNumThreads);
}

void ThreadPool::Exit()
{
    Get().ExitInternal();
}

ThreadPool::ThreadPool() = default;

ThreadPool& ThreadPool::Get()
{
    static ThreadPool pool;
    return pool;
}

bool ThreadPool::InitInternal(int aNumThreads)
{
    int numThreads = aNumThreads;
	if (aNumThreads <= 0)
	{
        numThreads = std::thread::hardware_concurrency()-1;
	}
    numThreads = numThreads <= 0 ? 1 : numThreads;

    myStop = false;
	for (size_t i = 0; i < numThreads; i++)
	{
		myThreads.emplace_back(&ThreadPool::Run, this);
	}

	return true;
}

void ThreadPool::ExitInternal()
{
    {
        std::unique_lock<std::mutex> lock(myMutex);
        myStop = true;
    }

    myCondition.notify_all();
    for (auto& thread : myThreads) 
    {
        thread.join();
    }
    myThreads.clear();
}

void ThreadPool::Run()
{
    while(true) {
        std::function<void()> currentTask;
        {
            std::unique_lock<std::mutex> lock(myMutex);
            myCondition.wait(lock, [this]() {
                return myStop || !myTaskQ.empty();
                });

            if (myStop && myTaskQ.empty())
            {
                break;
            }
            if (myTaskQ.empty())
            {
                continue;
            }
            currentTask = myTaskQ.front();
            myTaskQ.pop();
        }
        currentTask();
    }
}

void WaitAll::Add(std::future<void>&& aFuture)
{
    myFutures.push_back(std::move(aFuture));
}

void WaitAll::Wait()
{
    for (const auto& future:myFutures)
    {
        future.wait();
    }
}
