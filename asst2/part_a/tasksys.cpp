#include<thread>
#include<mutex>
#include<condition_variable>
#include<queue>
#include<vector>
#include <atomic>


#include "tasksys.h"

using namespace std;

IRunnable::~IRunnable() {}

ITaskSystem::ITaskSystem(int num_threads) {}
ITaskSystem::~ITaskSystem() {}

/*
 * ================================================================
 * Serial task system implementation
 * ================================================================
 */

const char* TaskSystemSerial::name() {
    return "Serial";
}

TaskSystemSerial::TaskSystemSerial(int num_threads): ITaskSystem(num_threads) {
}

TaskSystemSerial::~TaskSystemSerial() {}

void TaskSystemSerial::run(IRunnable* runnable, int num_total_tasks) {
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemSerial::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                          const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemSerial::sync() {
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelSpawn::name() {
    return "Parallel + Always Spawn";
}

TaskSystemParallelSpawn::TaskSystemParallelSpawn(int num_threads)
: ITaskSystem(num_threads),
_num_threads(num_threads)
{
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
}

TaskSystemParallelSpawn::~TaskSystemParallelSpawn() {}

void TaskSystemParallelSpawn::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Part A.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //

    

    std::vector<std::thread> workers;
    int num_manage =  num_total_tasks / _num_threads;
    int start = 0;
    int end = start + num_manage;
        
    for(int i = 0; i < _num_threads; i++){
        if( i == _num_threads-1){
            end = num_total_tasks;
        }

        workers.emplace_back([=](){
            for(int j = start; j < end; j++){
                runnable->runTask(j, num_total_tasks);
            }
        });

        start += num_manage;
        end = start + num_manage;
    }

    for(auto & t: workers){
        t.join();
    }


}

TaskID TaskSystemParallelSpawn::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                 const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelSpawn::sync() {
    // You do not need to implement this method.
    return;
}

/*
 * ================================================================
 * Parallel Thread Pool Spinning Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelThreadPoolSpinning::name() {
    return "Parallel + Thread Pool + Spin";
}

TaskSystemParallelThreadPoolSpinning::TaskSystemParallelThreadPoolSpinning(int num_threads): 
ITaskSystem(num_threads),
_num_threads(num_threads)
{
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //

    for(int i = 0; i < _num_threads; i++){
        _workers.emplace_back([this](){            
             workerLoop();
        });
    }

}

TaskSystemParallelThreadPoolSpinning::~TaskSystemParallelThreadPoolSpinning() {
    _stop = true;

    for(auto& t: _workers){
        t.join();
    }
}

void TaskSystemParallelThreadPoolSpinning::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Part A.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    // 
    {
        std::lock_guard<std::mutex> lock(_mtx);

        _runnable = runnable;
        _num_total_tasks = num_total_tasks;
        _remaining_tasks = num_total_tasks;

        for(int i = 0; i < num_total_tasks; i++){
        _task_queue.push(i);
        }    
    }

    while(_remaining_tasks > 0){
        std::this_thread::yield();
    }
}

void TaskSystemParallelThreadPoolSpinning::workerLoop(){
    while(!_stop){   
        int task_id = -1;
        IRunnable* runnable = nullptr;
        int total_tasks = 0;

        {
            std::lock_guard<std::mutex> lock(_mtx);

            if (!_task_queue.empty()) {
                task_id = _task_queue.front();
                _task_queue.pop();

                runnable = _runnable;
                total_tasks = _num_total_tasks;
            }
        }

        if (task_id != -1) {
            runnable->runTask(task_id, total_tasks);
            _remaining_tasks.fetch_sub(1);
        }else{
            std::this_thread::yield();
        }
    }
}

TaskID TaskSystemParallelThreadPoolSpinning::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                              const std::vector<TaskID>& deps) {
    // You do not need to implement this method.
    return 0;
}

void TaskSystemParallelThreadPoolSpinning::sync() {
    // You do not need to implement this method.
    return ;
}

/*
 * ================================================================
 * Parallel Thread Pool Sleeping Task System Implementation
 * ================================================================
 */

const char* TaskSystemParallelThreadPoolSleeping::name() {
    return "Parallel + Thread Pool + Sleep";
}

TaskSystemParallelThreadPoolSleeping::TaskSystemParallelThreadPoolSleeping(int num_threads): 
ITaskSystem(num_threads) 
{
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    for(int i = 0; i < num_threads; ++i){
        workers.emplace_back([this](){
            workerLoop();
        });
    }
}

//消费者函数
void TaskSystemParallelThreadPoolSleeping::workerLoop(){
    while(!_stop){                    
        int task_id = -1;
        {
            std::unique_lock<std::mutex> lock(mtx);
            g_cv.wait(lock, [this](){
                return !_tasks_queue.empty() || _stop;
            });

            if(_stop == true){
                break;
            }

            task_id = _tasks_queue.front();
            _tasks_queue.pop();
        }

        _runnable->runTask(task_id,_num_total_tasks);

        if(_remind_tasks.fetch_sub(1) == 1){
            g_cv.notify_one();
        }
    }
}

//生产者函数
void TaskSystemParallelThreadPoolSleeping::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS150 students will modify the implementation of this
    // method in Parts A and B.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //
    {
        std::unique_lock<std::mutex> lock(mtx);
        _num_total_tasks = num_total_tasks;
        _runnable = runnable;
        _remind_tasks = num_total_tasks;

        for (int i = 1; i < num_total_tasks; i++) {
            _tasks_queue.push(i);
        }  
    }

    g_cv.notify_all();

    std::unique_lock<std::mutex> lock(mtx);
    g_cv.wait(lock,[this](){
            return _remind_tasks == 0;
        });
}

TaskSystemParallelThreadPoolSleeping::~TaskSystemParallelThreadPoolSleeping() {
    //
    // TODO: CS149 student implementations may decide to perform cleanup
    // operations (such as thread pool shutdown construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    _stop.store(true);
    g_cv.notify_all(); 

    for(auto & t: workers){
        t.join();
    }

}

TaskID TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                    const std::vector<TaskID>& deps) {


    //
    // TODO: CS149 students will implement this method in Part B.
    //

    return 0;
}

void TaskSystemParallelThreadPoolSleeping::sync() {

    //
    // TODO: CS149 students will modify the implementation of this method in Part B.
    //

    return;
}
