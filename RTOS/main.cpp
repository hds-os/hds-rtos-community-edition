// HDS RTOS
// Copyright 2026 by HDS OS d.o.o.

// main.cpp - kernel main
#include "./core/init.h"
#include "./core/handlers.h"
using Core::Handlers;

#include "./hal/hal_init.h"
#include "./hal/hal_constants.h"
using HAL::MIN_USER_STACK_SIZE;

// To be called on startup. Not a real system call
// Prepares the kernel, initializes hal, then jumps to initializer task and never returns

extern "C" void launchKernel() {
    CPULocal::init();

    // TODO: Check stack sizes and where to put the stacks when MPU enabled
    static Core::StackMem<512> initializerStack;
    static Core::StackMem<512> faultHandlerStack;
    // TODO: See what to do when MPU enabled with InitTask/FaultHandlerTask and its memory context/regions
    Core::InitializerTask* initializerTask = Core::InitializerTask::getInstance();
    initializerTask->setInitializerStack(&initializerStack);
    Core::FaultHandlerTask* faultHandlerTask = Core::FaultHandlerTask::getInstance();
    faultHandlerTask->setFaultHandlerStack(&faultHandlerStack);

    Handlers::initHandlers();

    CPULocal::setRunning(initializerTask);
    CPULocal::setNextRunning(initializerTask);

    uint32_t bottom = HAL::getBottom(initializerStack.getAddr(), initializerStack.getSize());

    HAL::prepFirstTask(
        bottom, initializerTask); // First task will start in privileged mode, then it will switch to unprivileged mode
                                  // at the end of its run() function after initialization is done

    __builtin_unreachable();
}
