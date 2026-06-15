from typing import Any, Tuple, Sequence
import time

import capnp
from sim_control.ad_msg_idl.perception import perception_capnp
from sim_control.ad_msg_idl.perception.perception_capnp import ObjectFrame, Object
from sim_control.components.base_component import TimerComponent
from sim_control.senders.sender_factory import SenderFactory
from sim_control.libs.object_sensor import ObjectSenor


class FusionObjectComponent(TimerComponent):
    def on_init(self) -> bool:
        self.sender = SenderFactory.create_sender(self.config.get("sender"))
        self.sender.open()
        self.seq = 0
        self._object_sensor: ObjectSenor = self._deps["object_sensor"]
        return True

    def on_stop(self) -> bool:
        self.sender.close()
        return True

    def on_tick(self, ts: float) -> None:
        self._object_sensor.tick(int(ts * 1e9))
        object_list = self._object_sensor.data

        object_frame = ObjectFrame.new_message()
        object_frame.header.seq = self.seq
        object_frame.header.frameId = "frame_1"
        object_frame.header.time.nanoSec = time.time_ns()

        object_frame.frameTimestampNs = time.time_ns()
        object_frame.sensorId = 42

        object_items: Sequence[Object] = object_frame.init("perceptionObjectList", len(object_list))

        for i, origin_object in enumerate(object_list):
            object_item = object_items[i]
            object_item.sensorId = 0x08

            object_item.label = origin_object.label
            object_item.subtype = origin_object.sub_type
            object_item.typeConfidence = origin_object.type_confidence
            object_item.existenceConfidence = origin_object.exist_confidence
            object_item.occlusionStatus = origin_object.occlusion_status

            object_item.trackId = origin_object.track_id
            object_item.trackAgeTimeSecond = origin_object.track_age_s
            object_item.lastMeasureUpdateTimestampNs = origin_object.last_measure_ns
            object_item.trackStatus = origin_object.track_status

            object_item.sizeInfo.isValid = True
            object_item.sizeInfo.size.x = origin_object.bbox.x
            object_item.sizeInfo.size.y = origin_object.bbox.y
            object_item.sizeInfo.size.z = origin_object.bbox.z
            object_item.sizeInfo.sizeUncertainty.x.x = 1.0
            object_item.sizeInfo.sizeUncertainty.y.y = 1.0
            object_item.sizeInfo.sizeUncertainty.z.z = 1.0

            object_item.directionInfo.isValid = True
            object_item.directionInfo.directionYpr.x = origin_object.rotation_vcs.z
            object_item.directionInfo.directionYpr.y = origin_object.rotation_vcs.y
            object_item.directionInfo.directionYpr.z = origin_object.rotation_vcs.x
            object_item.directionInfo.directionYprUncertainty.x.x = 1.0
            object_item.directionInfo.directionYprUncertainty.y.y = 1.0
            object_item.directionInfo.directionYprUncertainty.z.z = 1.0
            object_item.directionInfo.yaw = origin_object.rotation_vcs.z
            object_item.directionInfo.yawUncertainty = 1.0
            object_item.directionInfo.yawRate = origin_object.rotation_rate_vcs.z
            object_item.directionInfo.yawRateUncertainty = 1.0

            object_item.motionInfo.isValid = True
            object_item.motionInfo.center.x = origin_object.location_vcs.x
            object_item.motionInfo.center.y = origin_object.location_vcs.y
            object_item.motionInfo.center.z = origin_object.location_vcs.z
            object_item.motionInfo.centerUncertainty.x.x = 1.0
            object_item.motionInfo.centerUncertainty.y.y = 1.0
            object_item.motionInfo.centerUncertainty.z.z = 1.0

            object_item.motionInfo.velocity.x = origin_object.vel_vcs_ms.x
            object_item.motionInfo.velocity.y = origin_object.vel_vcs_ms.y
            object_item.motionInfo.velocity.z = origin_object.vel_vcs_ms.z
            object_item.motionInfo.velocityUncertainty.x.x = 1.0
            object_item.motionInfo.velocityUncertainty.y.y = 1.0
            object_item.motionInfo.velocityUncertainty.z.z = 1.0

            object_item.motionInfo.acceleration.x = origin_object.accl_vcs_mss.x
            object_item.motionInfo.acceleration.y = origin_object.accl_vcs_mss.y
            object_item.motionInfo.acceleration.z = origin_object.accl_vcs_mss.z
            object_item.motionInfo.accelerationUncertainty.x.x = 1.0
            object_item.motionInfo.accelerationUncertainty.y.y = 1.0
            object_item.motionInfo.accelerationUncertainty.z.z = 1.0

            object_item.motionInfo.jerk.x = origin_object.jerk_vcs_ms3.x
            object_item.motionInfo.jerk.y = origin_object.jerk_vcs_ms3.y
            object_item.motionInfo.jerk.z = origin_object.jerk_vcs_ms3.z
            object_item.motionInfo.jerkUncertainty.x.x = 1.0
            object_item.motionInfo.jerkUncertainty.y.y = 1.0
            object_item.motionInfo.jerkUncertainty.z.z = 1.0

            # 速度方向
            object_item.motionInfo.velocityHeading = origin_object.vel_yaw
            object_item.motionInfo.velocityHeadingUncertainty = 1.0
            object_item.motionInfo.velocityHeadingRate = origin_object.vel_yaw_rate
            object_item.motionInfo.velocityHeadingRateUncertainty = 1.0
            # object_item.motionInfo.relativeVelocity

            object_item.motionInfo.motionStatus = origin_object.motion_status
            object_item.motionStatus = origin_object.motion_status
            if origin_object.motion_status == 3:
                object_item.motionMovingScore = 1
            elif origin_object.motion_status == 2:
                object_item.motionStoppedScore = 1

            object_item.derivedtype = "fusionObject"
            object_item.isOnBike = origin_object.w_on_bike

        res = self.sender.send(object_frame.to_bytes())
        self.seq += 1
