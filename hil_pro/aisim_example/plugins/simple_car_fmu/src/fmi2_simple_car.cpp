/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/
//AIM_ENABLE_INVALID_UTF8
#include "fmi2Functions.h"

#include <iostream>
#include <fstream>
#include "simple_car.h"

#if __GNUC__ >= 4
#pragma GCC visibility push(default)
#endif

static SimpleCar only_one_car;
static bool car_is_used = false;
static const bool log_on = false;

void log_to_file(const std::string line)
{
    if (log_on)
    {
        static std::ofstream log_file;
        static std::string prev_line;
        if (!log_file.is_open())
        {
            std::cout << "simple_car_fmu_log.txt file created.\n.";
            log_file.open("simple_car_fmu_log.txt");
        }
        if (prev_line != line)
        {
            if (!prev_line.empty())
            {
                log_file << '\n';
            }
            log_file << line;
            prev_line = line;
        }
        else
        {
            log_file << '.';
        }
    }
}

//FMI 2.0 Common Functions for ME and CS:
const char* fmi2GetVersion()
{
    log_to_file("fmi2GetVersion()");
    return "2.0";
}

fmi2Status fmi2SetDebugLogging(fmi2Component /*c*/, fmi2Boolean /*loggingOn*/, size_t /*n*/, const fmi2String /*cat*/[])
{
    //log_on = (loggingOn == fmi2True);
    log_to_file("fmi2SetDebugLogging()");
    return fmi2OK;
}

fmi2Component fmi2Instantiate(
    fmi2String /*instanceName*/,
    fmi2Type fmuType,
    fmi2String /*GUID*/,
    fmi2String /*resourceLocation*/,
    const fmi2CallbackFunctions* /*functions*/,
    fmi2Boolean /*visible*/,
    fmi2Boolean /*loggingOn*/)
{
    log_to_file("fmi2Instantiate()");

    if (car_is_used)
    {
        std::cerr << "\nOnly one car can be used from this fmu.";
        return nullptr;
    }

    if (fmuType != fmi2CoSimulation)
    {
        std::cerr << "\nCo-Simulation is supported only.";
        return nullptr;
    }

    car_is_used = true;
    return &only_one_car;
}

void fmi2FreeInstance(fmi2Component /*c*/)
{
    log_to_file("fmi2FreeInstance()");
    car_is_used = false;
}

fmi2Status fmi2SetupExperiment(
    fmi2Component /*c*/,
    fmi2Boolean /*toleranceDefined*/,
    fmi2Real /*tolerance*/,
    fmi2Real /*startTime*/,
    fmi2Boolean /*stopTimeDefined*/,
    fmi2Real /*stopTime*/)
{
    log_to_file("fmi2SetupExperiment()");
    //Nothing to do.
    return fmi2OK;
}

fmi2Status fmi2Terminate(fmi2Component /*c*/)
{
    log_to_file("fmi2Terminate()");
    //Nothing to do.
    return fmi2OK;
}

fmi2Status fmi2Reset(fmi2Component /*c*/)
{
    log_to_file("fmi2Reset()");
    only_one_car = SimpleCar();
    return fmi2OK;
}

fmi2Status fmi2EnterInitializationMode(fmi2Component /*c*/)
{
    log_to_file("fmi2EnterInitializationMode()");
    return fmi2OK;
}

fmi2Status fmi2ExitInitializationMode(fmi2Component /*c*/)
{
    log_to_file("fmi2ExitInitializationMode()");
    return fmi2OK;
}

/**************************************************************
Getters:
***************************************************************/

fmi2Status fmi2GetReal(fmi2Component /*c*/, const fmi2ValueReference vr[], size_t nvr, fmi2Real value[])
{
    log_to_file("fmi2GetReal()");
    for (size_t i = 0; i < nvr; ++i)
    {
        value[i] = only_one_car.GetValue(vr[i]);
    }
    return fmi2OK;
}

fmi2Status fmi2GetInteger(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /* nvr*/, fmi2Integer /*value*/[])
{
    log_to_file("fmi2GetInteger()");
    return fmi2OK;
}

fmi2Status fmi2GetBoolean(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /* nvr*/, fmi2Boolean /*value*/[])
{
    log_to_file("fmi2GetBoolean()");
    return fmi2OK;
}

fmi2Status fmi2GetString(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /* nvr*/, fmi2String /*value*/[])
{
    log_to_file("fmi2GetString()");
    return fmi2OK;
}


/**************************************************************
Setters:
***************************************************************/


fmi2Status fmi2SetReal(fmi2Component /*c*/, const fmi2ValueReference vr[], size_t nvr, const fmi2Real value[])
{
    log_to_file("fmi2SetReal()");
    for (size_t i = 0; i < nvr; ++i)
    {
        only_one_car.SetValue(vr[i], value[i]);
    }

    return fmi2OK;
}

fmi2Status fmi2SetInteger(fmi2Component /* c*/, const fmi2ValueReference /*vr*/[], size_t /* nvr*/, const fmi2Integer /*value*/[])
{
    log_to_file("fmi2SetInteger()");
    return fmi2OK;
}

fmi2Status fmi2SetBoolean(fmi2Component /* c*/, const fmi2ValueReference /*vr*/[], size_t /* nvr*/, const fmi2Boolean /*value*/[])
{
    log_to_file("fmi2SetBoolean()");
    return fmi2OK;
}  //fmi2SetBoolean

fmi2Status fmi2SetString(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /*nvr*/, const fmi2String /*value*/[])
{
    log_to_file("fmi2SetString()");
    return fmi2OK;
}

const char* fmi2GetTypesPlatform()
{
    log_to_file("fmi2GetTypesPlatform()");
    return fmi2TypesPlatform;
}

//-------------------------------------------------------------------------------------
// FMI 2.0 CS Functions:

fmi2Status
fmi2SetRealInputDerivatives(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /*nvr*/, const fmi2Integer /*order*/[], const fmi2Real /*value*/[])
{
    log_to_file("fmi2SetRealInputDerivatives()");
    //Not used.
    return fmi2Warning;
}

fmi2Status
fmi2GetRealOutputDerivatives(fmi2Component /*c*/, const fmi2ValueReference /*vr*/[], size_t /*nvr*/, const fmi2Integer /*order*/[], fmi2Real /*value*/[])
{
    log_to_file("fmi2GetRealOutputDerivatives()");
    //Not used.
    return fmi2Warning;
}

fmi2Status fmi2CancelStep(fmi2Component /*c*/)
{
    log_to_file("fmi2CancelStep");
    //Nothing to do.
    return fmi2OK;
}

fmi2Status fmi2DoStep(fmi2Component /*c*/, fmi2Real /*currentCommunicationPoint*/, fmi2Real communicationStepSize, fmi2Boolean /*newStep*/)
{
    log_to_file("fmi2DoStep()");
    only_one_car.DoStep(communicationStepSize);
    return fmi2OK;
}  //fmi2DoStep

//GetStatus functions:
fmi2Status fmi2GetStatus(fmi2Component /*c*/, const fmi2StatusKind /*s*/, fmi2Status* /*value*/)
{
    log_to_file("fmi2GetStatus()");
    //Should not be called.
    return fmi2Warning;
}

fmi2Status fmi2GetRealStatus(fmi2Component /*c*/, const fmi2StatusKind /*s*/, fmi2Real* /*value*/)
{
    log_to_file("fmi2GetRealStatus()");
    //Should not be called.
    return fmi2Warning;
}

fmi2Status fmi2GetIntegerStatus(fmi2Component /*c*/, const fmi2StatusKind /*s*/, fmi2Integer* /*value*/)
{
    log_to_file("fmi2GetIntegerStatus()");
    //Should not be called.
    return fmi2Warning;
}

fmi2Status fmi2GetBooleanStatus(fmi2Component /*c*/, const fmi2StatusKind /*s*/, fmi2Boolean* /*value*/)
{
    log_to_file("fmi2GetBooleanStatus()");
    //Should not be called.
    return fmi2Warning;
}

fmi2Status fmi2GetStringStatus(fmi2Component /*c*/, const fmi2StatusKind /*s*/, fmi2String* /*value*/)
{
    log_to_file("fmi2GetStringStatus()");
    //Should not be called.
    return fmi2Warning;
}


//-------------------------------------------------------------------------------------
// FMI 2.0 ME Functions:
fmi2Status fmi2EnterEventMode(fmi2Component /*c*/)
{
    log_to_file("fmi2EnterEventMode()");
    return fmi2Error;
}

fmi2Status fmi2NewDiscreteStates(fmi2Component /*c*/, fmi2EventInfo* /*eventInfo*/)
{
    log_to_file("fmi2NewDiscreteStates()");
    return fmi2Error;
}

fmi2Status fmi2EnterContinuousTimeMode(fmi2Component /*c*/)
{
    log_to_file("fmi2EnterContinuousTimeMode()");
    return fmi2Error;
}

fmi2Status fmi2SetTime(fmi2Component /*c*/, fmi2Real /*fmitime*/)
{
    log_to_file("fmi2SetTime()");
    return fmi2Error;
}

fmi2Status fmi2SetContinuousStates(fmi2Component /*c*/, const fmi2Real /*x*/[], size_t /*nx*/)
{
    log_to_file("fmi2SetContinuousStates()");
    return fmi2Error;
}

//Is this really ME-only function?
fmi2Status fmi2CompletedIntegratorStep(
    fmi2Component /*c*/,
    fmi2Boolean /*noSetFMUStatePriorToCurrentPoint*/,
    fmi2Boolean* /*enterEventMode*/,
    fmi2Boolean* /*terminateSimulation*/)
{
    log_to_file("fmi2CompletedIntegratorStep()");
    //Nothing to do
    return fmi2Error;
}

fmi2Status fmi2GetDerivatives(fmi2Component /*c*/, fmi2Real /*derivatives*/[], size_t /*nx*/)
{
    log_to_file("fmi2GetDerivatives()");
    return fmi2Error;
}

fmi2Status fmi2GetEventIndicators(fmi2Component /*c*/, fmi2Real /*eventIndicators*/[], size_t /*ni*/)
{
    log_to_file("fmi2GetEventIndicators()");
    return fmi2Error;
}

fmi2Status fmi2GetContinuousStates(fmi2Component /*c*/, fmi2Real /*states*/[], size_t /*nx*/)
{
    log_to_file("fmi2GetContinuousStates()");
    return fmi2Error;
}

fmi2Status fmi2GetNominalsOfContinuousStates(fmi2Component /*c*/, fmi2Real /*x_nominal*/[], size_t /*nx*/)
{
    log_to_file("fmi2GetNominalsOfContinuousStates()");
    return fmi2Error;
}
