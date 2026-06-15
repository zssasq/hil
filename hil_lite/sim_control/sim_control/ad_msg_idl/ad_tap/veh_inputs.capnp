@0xf17fce08ffb559b5;

using Cxx = import "/capnp/c++.capnp";
$Cxx.namespace("chery::rscl::veh_inputs");

using StdHeader = import "/ad_msg_idl/std_msgs/header.capnp";

struct BVehHMIButtonCAN {
    ihu7CPOnOff @0 : UInt32;
    ihu7NOCOnOffSts @1 : UInt32;
    ihu7ALCDrvrCfmOnOffSts @2 : UInt32;
    ihu7ALCDrvSty @3 : UInt32;
    ihu7DCLCOnOff @4 : UInt32;
    ihu7DrvAssiStyle @5 : UInt32;
    setDefault @6 : UInt32;
    navSpeedLimitStatus @7 : UInt32;
    navSpeedLimit @8 : UInt32;
    navSpeedLimitUnits @9 : UInt32;
    navCurrRoadType @10 : UInt32;
    ihuDriveMode @11 : UInt32;
    resdSLASpdLimChgAudSwSet @12 : UInt32;
    ihu11SLASwtSet @13 : UInt32;
    ihu11SCFSwtSet @14 : UInt32;
    ihu11TJACAExitTextInfoSwtSet @15 : UInt32;
    ihu11DAISwtSet @16 : UInt32;
    ihu11HMASwtSet @17 : UInt32;
    ihu11IESSwtSet @18 : UInt32;
    ihu11TSISwtSet @19 : UInt32;
    ihu11TLISwtSet @20 : UInt32;
    ihu11LDWSwtSet @21 : UInt32;
    ihu11WarnModSwtSet @22 : UInt32;
    ihu11LDPSwtSet @23 : UInt32;
    ihu11LDWLDPSnvtySet @24 : UInt32;
    ihu11ELKSwtSet @25 : UInt32;
    slwfOnOffSet @26 : UInt32;
    slaSpdlimitWarningAudSWSet @27 : UInt32;
    ihu29SLAMode @28 : UInt32;
    ihu29SpeedLmtNmberAb @29 : UInt32;
    ihu29SpeedLmtNmberE @30 : UInt32;
    displayVehicleSpeed @31 : UInt32;
    mfsCruiseControl @32 : UInt32;
    mfsRESPlus @33 : UInt32;
    mfsSETMinus @34 : UInt32;
    mfsTimeGapAdd @35 : UInt32;
    mfsTimeGapReduce @36 : UInt32;
    mfsLeftRoller @37 : UInt32;
    mfsLeRollrUpDwnAdjSteps @38 : UInt32;
    ihu29VoiceRem @39 : UInt32; 
}

struct BVehBodyControlSystem {
    rhTurnlightSts @0 : UInt32;
    lhTurnlightSts @1 : UInt32;
    highBeamSts @2 : UInt32;
    lowBeamSts @3 : UInt32;
    keySts @4 : UInt32;
    directionIndRight @5 : UInt32;
    directionIndLeft @6 : UInt32;
    hazardLightSW @7 : UInt32;
    autoLightSW @8 : UInt32;
    driverDoorSts @9 : UInt32;
    psngrDoorSts @10 : UInt32;
    hoodSts @11 : UInt32;
    rhrDoorSts @12 : UInt32;
    lhrdoorSts @13 : UInt32;
    trunkSts @14 : UInt32;
    driverDoorStsQbit @15 : UInt32;
    hMASW @16 : UInt32;
    rearFogLightSts @17 : UInt32;
    frontFogLightSts @18 : UInt32;
    highBeamSWSts @19 : UInt32;
    lhTurnSW @20 : UInt32;
    rhTurnSW @21 : UInt32;
    wiperSts @22 : UInt32;
    trailerConnectSts @23 : UInt32;
    icm5DriverSeatBeltSwitch @24 : UInt32;
    driverSeatBeltSwitchQbit @25 : UInt32;
    csa2TurnSigLvrCmd @26 : UInt32;
    idcu9AVPReqLeRiLi @27 : UInt32;
    flzcuFrontWiperWipingStatus @28 : UInt32;
    acu3CrashOutputSts @29 : UInt32;
    reserved @30 : UInt32;
    reserved1 @31 : UInt32;
}

struct BVehSteerSystem {
    torsionBarTorque @0 : Float32;
    steeringAngle @1 : Float32;
    steeringAngleSpeed @2 : Float32;
    epsFailSts @3 : UInt32;
    epsSteeringAngleCalibrationSts @4 : UInt32;
    torsionBarTorqueDir @5 : UInt32;
    tosionBarTorqueValid @6 : UInt32;
    epsControlStatus @7 : UInt32;
    ePS4HptcVibSrvAvl @8 : UInt32;
    angleFailure @9 : UInt32;
    steeringAngleValidData @10 : UInt32;
    steeringAngleSpeedValidData @11 : UInt32;
    hodOnOffSts @12 : UInt32;
    hodOnOffStsValid @13 : UInt32;
    hodHandOnSts @14 : UInt32;
    eps4SteerDrvrOvrd @15 : UInt32;
    eps4SteerDrvrOvrdVld @16 : UInt32;
    eps4AgPilotCtrlAvl @17 : UInt32;
    eps4AgPilotCtrlSts @18 : UInt32;
    eps4SteerMod @19 : UInt32;    
    reserved @20 : UInt32;
    reserved1 @21 : UInt32;
    reserved2 @22 : UInt32;  
}

struct BVehBrakeSystem {
    absESP1VehicleSpeedVSOSig @0 : Float32;
    lhfWheelSpeedRaw @1 : Float32;
    lhrWheelSpeedRaw @2 : Float32;
    rhfWheelSpeedRaw @3 : Float32;
    rhrWheelSpeedRaw @4 : Float32;
    ipbInputRodStroke @5 : Float32;
    yawRate @6 : Float32;
    lateralAcceleration @7 : Float32;
    longitudinalAcceleration @8 : Float32;
    wheelBrakeForce @9 : Float32;
    lhfWheelSpeedRPM @10 : Float32;
    rhfWheelSpeedRPM @11 : Float32;
    lhrWheelSpeedRPM @12 : Float32;
    rhrWheelSpeedRPM @13 : Float32;
    absESP1PressureMasterCylinder @14 : UInt32;
    ipbSimulatorPressure @15 : UInt32;
    absESP1ABSFailSts @16 : UInt32;
    absESP1ABSActive @17 : UInt32;
    absESP1VDCFailSts @18 : UInt32;
    absESP1VDCActive @19 : UInt32;
    absESP1TCSFailSts @20 : UInt32;
    absESP1TCSActive @21 : UInt32;
    absESP1HDCCtrlSts @22 : UInt32;
    absESP1HDCFailSts @23 : UInt32;
    absESP1ESPSwitchStatus @24 : UInt32;
    esp1PressureMasCylindValidData @25 : UInt32;
    ipbSimulatorPressureStatus @26 : UInt32;
    esp1VehicleSpeedVSOSigValidData @27 : UInt32;
    vehicleStandstill @28 : UInt32;
    ecdTempOff @29 : UInt32;
    dcFail @30 : UInt32;
    vlcActive @31 : UInt32;
    vlcAvailable @32 : UInt32;
    cddActive @33 : UInt32;
    cddAvailable @34 : UInt32;
    lhfWheelDriveDirection @35 : UInt32;
    lhfWheelSpeedRawValidData @36 : UInt32;
    rhfWheelDriveDirection @37 : UInt32;
    rhfWheelSpeedRawValidData @38 : UInt32;
    lhrWheelDriveDirection @39 : UInt32;
    lhrWheelSpeedRawValidData @40 : UInt32;
    rhrWheelDriveDirection @41 : UInt32;
    rhrWheelSpeedRawValidData @42 : UInt32;
    yawrateSigValidData @43 : UInt32;
    lateralAccelerationSigValidData @44 : UInt32;
    longitudinalAccelerationSigValid @45 : UInt32;
    epbEPBAvlSt @46 : UInt32;
    epbStatus @47 : UInt32;
    epbDynBrkgSt @48 : UInt32;
    epbErrorStatus @49 : UInt32;
    ipbInputRodStrokeStatus @50 : UInt32;
    vcuBrakePedalStsValidData @51 : UInt32;
    vcuBrakePedalSts @52 : UInt32;
    brkCtlAvl @53 : UInt32;
    brkActSts @54 : UInt32;
    reserved @55 : UInt32;
    reserved1 @56 : UInt32;
}

struct BVehPowerTrainSystem {
    acceleratorPosRaw @0 : Float32;
    ems1EngineSpeed @1 : Float32;
    meanEffectiveTorque @2 : Float32;
    engineTorqueDriverRequest @3 : Float32;
    ecgpOvrd @4 : Float32;
    gasPedalPosition @5 : Float32;
    torqueLimitation @6 : Float32;
    gearRatio @7 : Float32;
    hcu6MaxTorqueWheel @8 : Float32;
    hcu6MinTorqueWheel @9 : Float32;
    hcuGasPedalPosition @10 : Float32;
    actualGear @11 : UInt32;
    driverMode @12 : UInt32;
    targetGear @13 : UInt32;
    gearShiftPos @14 : UInt32;
    ecgpOvrdInvalidData @15 : UInt32;
    engineSts @16 : UInt32;
    gasPedalPositionInvalidData @17 : UInt32;
    actualGearValidData @18 : UInt32;
    targetGearValidData @19 : UInt32;
    hcu6ECGPOvrd @20 : UInt32;
    hcu6ECGPOvrdInvalidData @21 : UInt32;
    prndGearAct @22 : UInt32;
    prndGearActValidData @23 : UInt32;
    prndGearTarget @24 : UInt32;
    hcuPTReady @25 : UInt32;
    hcuPowertrainFault @26 : UInt32;
    hcuPowerLimit @27 : UInt32;
    hcuGasPedalPositionInvalidData @28 : UInt32;
    accCtlAvl @29 : UInt32;
    accActSts @30 : UInt32;
    reserved @31 : UInt32;
}

struct BVehFuncSts {
    apaActive @0 : UInt32;
    fcmFRM6FCWMode @1 : UInt32;
    fcmFRM6AEBMode @2 : UInt32;
    rlcr2RAEBONOFFSts @3 : UInt32;
    rlcr2RCTBONOFFSts @4 : UInt32;
    crashOutputSts @5 : UInt32;
    idcu12FCTAWarnLe @6 : UInt32;
    idcu12FCTAWarnRi @7 : UInt32;
    idcuFCTBTexInfo @8 : UInt32;
    idcuHWFailureTextInfo @9 : UInt32;
    lbsdlcaWrnngSts @10 : UInt32;
    rbsdlcaWrnngSts @11 : UInt32;
}

struct BVehState {
    autoHoldStatus @0 : Int32;
    scmActive @1 : Bool;
    scmAvailable @2 : Bool;
    dtcIntervention @3 : Bool;
    dtcAvailable @4 : Bool;
    dtcActive @5 : Bool;
    noBrakeForce @6 : Bool;
    hhcFailStatu @7 : Bool;
    hhcActive @8 : Bool;
    switchOffCruiseControl @9 :Bool;
    aebActive @10 :Bool;
    aebAvailable @11 :Bool;
    cdpActive @12 :Bool;
    cdpFailStatus @13 : Bool;
    ebdFailStatus @14 : Bool;
    accelerationPedalPositionValid @15 :Bool;
    yasCalibrated @16 :Bool;
    driverPedalPressure @17 : Float32;
    driverPedalPressureValid @18 : Bool;
    abpActive @19 :Bool;
    abpAvailable @20 :Bool;
    awbActive @21 :Bool;
    awbAvailable @22 : Bool;
    abaActive @23 :Bool;
    abaAvailable @24 :Bool;
    abaLevel @25 : Int32;
    frontLeftSeatOccupied @26 : Bool;
    frontLeftSeatBeltFaultStatus @27 : Bool;
    powerMode @28 :Int32;
    leftFrontTirePressure @29 :Int32;
    rightFrontTirePressure @30 :Int32;
    leftRearTirePressure @31 : Int32;
    rightRearTirePressure @32 : Int32;
}

struct VehCanInputs {
    header @0 :StdHeader.Header;
    hmiInfo @1 : BVehHMIButtonCAN;
    bcmInfo @2 : BVehBodyControlSystem;
    steerInfo @3 : BVehSteerSystem;
    brakeInfo @4 : BVehBrakeSystem;
    ptInfo @5 : BVehPowerTrainSystem;
    funvStsInfo @6 : BVehFuncSts;
    vehicleState@7 : BVehState;
}

struct VehEthInputs {
    header @0 :StdHeader.Header;
    fsraCruiseSpdOffsetSpd @1 : Int32;
    fsraCruiseSpdOffsetPercent @2 : Int32;
    isliCruiseSpdRelOffset @3 : Int32;
    icaEnableBtnSts @4 : UInt32;
    fsraSpdSetMod @5 : UInt32;
    fsraCruiseSpdMod @6 : UInt32;
    fsraCruiseSpdOffsetMod @7 : UInt32;
    isliWarnMod @8 : UInt32;
    isliSpdOffsetMod @9 : UInt32;
    isliCruiseSpdAbdOffset @10 : UInt32;
    lksSettingSt @11 : UInt32;
    ldwWarnType @12 : UInt32;
    elkSettingSt @13 : UInt32;
    nopEnableBtnSts @14 : UInt32;
    nopQuickStartBtnSts @15 : UInt32;
    nopLaneChangeStyle @16 : UInt32;
    nopLaneChangeMod @17 : UInt32;
    nopLaneChangeWarnType @18 : UInt32;
    uNOPEnableBtnSts @19 : UInt32;
    voiceRemindSettingSt @20 : UInt32;
    drivingVoiceRemindSettingSt @21 : UInt32;
    nraSettingSt @22 : UInt32;
    intelligentHighBeamSWSts @23 : UInt32;
    fogStsE @24 : UInt32;
    enumAomCommand @25 : UInt32;
    hmaSwStsE @26 : UInt32;
    tpmsSysErr @27 : UInt32;
    reserved @28 : UInt32;
}
