#include "tasksys.h"

#include <iostream>
#include <mutex>
#include <queue>
#include <thread>
#include <atomic>
#include <condition_variable>
#include <vector>
#include <algorithm>


IRunnable::~IRunnable() {}

ITaskSystem::ITaskSystem(int num_threads) {}
ITaskSystem::~ITaskSystem() {}

typedef struct {
    IRunnable* runfunction;
    int count;
    std::vector<TaskID> attach;
    TaskID tid;
}  TaskBatch;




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
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemSerial::sync() {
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

TaskSystemParallelSpawn::TaskSystemParallelSpawn(int num_threads): ITaskSystem(num_threads) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
}

TaskSystemParallelSpawn::~TaskSystemParallelSpawn() {}

void TaskSystemParallelSpawn::run(IRunnable* runnable, int num_total_tasks) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemParallelSpawn::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                 const std::vector<TaskID>& deps) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemParallelSpawn::sync() {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelSpawn in Part B.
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

TaskSystemParallelThreadPoolSpinning::TaskSystemParallelThreadPoolSpinning(int num_threads): ITaskSystem(num_threads) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
}

TaskSystemParallelThreadPoolSpinning::~TaskSystemParallelThreadPoolSpinning() {}

void TaskSystemParallelThreadPoolSpinning::run(IRunnable* runnable, int num_total_tasks) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}

TaskID TaskSystemParallelThreadPoolSpinning::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                              const std::vector<TaskID>& deps) {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }

    return 0;
}

void TaskSystemParallelThreadPoolSpinning::sync() {
    // NOTE: CS149 students are not expected to implement TaskSystemParallelThreadPoolSpinning in Part B.
    return;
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
ITaskSystem(num_threads),
_num_threads(num_threads)
{
    //
    // TODO: CS149 student implementations may decide to perform setup
    // operations (such as thread pool construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
    //工作线程池
    for(int i = 0; i < _num_threads - 1; ++i){
        workers.emplace_back([this](){
            taskLoop();
        });
    }

    //检查线程
    std::thread tcheck([this](){
        taskcheck();
    });
}


//任务检查线程
void TaskSystemParallelThreadPoolSleeping::taskcheck(){
   
    while(!_stop){
        {
            std::unique_lock<std::mutex> lock(mtx);

            g_cv.wait(lock, [this](){
                return !waiting_queue.empty();
            });

            for(auto it = waiting_queue.begin();  it != waiting_queue.end();){
                TaskBatch & batch = *it;
                bool all_finished = true;       //依赖标记

                //检查依赖是否决定是否移到就绪队列
                for(auto & id : batch.attach){
                    auto is = std::find(compeleted_ids.begin(), compeleted_ids.end(), id);
                    if(is == compeleted_ids.end()){
                        all_finished = false;
                    }

                }

                //移到就绪队列
                if(all_finished){
                    waiting_queue.erase(it);
                    ready_queue.push(batch);
                }else{
                    it++;
                }

            }

        }

    }
    
}


//消费者线程池
void TaskSystemParallelThreadPoolSleeping::taskLoop(){
    while(!_stop){

        TaskBatch myBatch;
        {
            std::unique_lock<std::mutex> lock(mtx);

            g_cv.wait(lock, [this](){
                return !ready_queue.empty();
            });

            TaskBatch myBatch = ready_queue.front();
            ready_queue.pop();
        }

        IRunnable* runnable = myBatch.runfunction;
        int num_total_tasks = myBatch.count;
        TaskID current = myBatch.tid;

        for(int j = 0; j< num_total_tasks; j++){
        runnable->runTask(j, num_total_tasks);
        }

        compeleted_ids.push_back(current);
        //唤醒检查线程
        g_cv.notify_one();

    }
}

//生产者线程
TaskID TaskSystemParallelThreadPoolSleeping::runAsyncWithDeps(IRunnable* runnable, int num_total_tasks,
                                                    const std::vector<TaskID>& deps) {


    //
    // TODO: CS149 students will implement this method in Part B.
    //
    TaskBatch myBatch;
    myBatch.count = num_total_tasks;
    myBatch.runfunction = runnable;
    for(auto & id: deps){
        myBatch.attach.push_back(id);
    }
    myBatch.tid = _tid;
    _tid++;

    {   
        //主线程   
        std::unique_lock<std::mutex> lock(mtx);

        if(myBatch.attach.empty()){
            ready_queue.push(myBatch);
        }else{
            waiting_queue.push(myBatch);
        }



    }


    return myBatch.tid;
}

void TaskSystemParallelThreadPoolSleeping::sync() {

    //
    // TODO: CS149 students will modify the implementation of this method in Part B.
    //

    return;
}

TaskSystemParallelThreadPoolSleeping::~TaskSystemParallelThreadPoolSleeping() {
    //
    // TODO: CS149 student implementations may decide to perform cleanup
    // operations (such as thread pool shutdown construction) here.
    // Implementations are free to add new class member variables
    // (requiring changes to tasksys.h).
    //
}

void TaskSystemParallelThreadPoolSleeping::run(IRunnable* runnable, int num_total_tasks) {


    //
    // TODO: CS149 students will modify the implementation of this
    // method in Parts A and B.  The implementation provided below runs all
    // tasks sequentially on the calling thread.
    //

    for (int i = 0; i < num_total_tasks; i++) {
        runnable->runTask(i, num_total_tasks);
    }
}