#pragma once
#include <thread>
#include <mutex>
#include <vector>
#include <condition_variable>
#include <queue>
#include <functional>
#include <future>
#include <utility>
#include <type_traits>

//Based on these tutorials
//https://dev.to/ish4n10/making-a-thread-pool-in-c-from-scratch-bnm
//https://medium.com/@bhushanrane1992/getting-started-with-c-thread-pool-b6d1102da99a
//TODO ParallelFor (Fn&&)
//Also look into DennisGustavssons lockless/spinlock thingy because cool 

class ThreadPool
{
public:

	~ThreadPool();

	static bool Init(int aNumThreads = 0);
	static void Exit();

	template<typename F, typename... Args>
	static auto Enqueue(F&& f, Args&&... args) -> std::future<decltype(f(args...))>;

private:
	ThreadPool();
	static ThreadPool& Get();
	bool InitInternal(int aNumThreads = 0);
	void ExitInternal();
	

	template<typename F, typename... Args>
	auto EnqueueInternal(F&& f, Args&&... args) -> std::future<decltype(f(args...))>;

	void Run();

	std::vector<std::thread> myThreads;
	std::queue<std::function<void()>> myTaskQ;
	std::mutex myMutex;
	std::condition_variable myCondition;
	bool myStop = false;
};

struct WaitAll
{
	std::vector<std::future<void>> myFutures;
	void Add(std::future<void>&& aFuture);
	void Wait();
};


template<typename F, typename ...Args>
inline auto ThreadPool::Enqueue(F&& f, Args && ...args) -> std::future<decltype(f(args ...))>
{
	return Get().EnqueueInternal(std::forward<F>(f), std::forward<Args>(args)...);
}

template<typename F, typename... Args>
inline auto ThreadPool::EnqueueInternal(F&& f, Args&&... args) -> std::future<decltype(f(args...))> 
{
	auto func = std::bind(std::forward<F>(f), std::forward<Args>(args)...);
	auto encapsulated_ptr =
		std::make_shared<std::packaged_task<decltype(f(args...))()>>
		(func);

	//std::future<std::invoke_result_t<F(Args...)>>
	auto	future_object = encapsulated_ptr->get_future();
	{
		std::unique_lock<std::mutex> lock(myMutex);
		myTaskQ.emplace([encapsulated_ptr]() {
			(*encapsulated_ptr)();
			});
	}
	myCondition.notify_one();
	return future_object;
}
