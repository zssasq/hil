from typing import Dict, Any, List, Sequence, Tuple, Union, TypeVar
import time
import math
from threading import RLock
import carla
from sim_control.libs.object_sensor import utils

from sim_control.libs.object_sensor.data_types import ObjectItem, Vector3D
from sim_control.libs.object_sensor.object_mapping import ObjectClassMapping


# sensor 中记录 last frame 中的目标id，用于 age 计数
CarlaObject = TypeVar("CarlaObject", carla.Vehicle, carla.Walker)


class ObjectSenor:
    def __init__(self, carla_world) -> None:
        self._world = carla_world
        self._data: List[ObjectItem] = []
        self._last_obj_map: Dict[int, ObjectItem] = {}
        self._last_frame_ns = 0
        self._track_id = 1
        self._rear_axis_center_offset = carla.Location(-1.0, 0.0, 0.0)
        self._lock = RLock()

    @property
    def data(self) -> List[ObjectItem]:
        with self._lock:
            return self._data

    def tick(self, time_ns: int) -> None:
        carla_world = self._world

        actor_list = carla_world.get_actors()

        vehicles = actor_list.filter("vehicle.*")
        walkers = actor_list.filter("walker.*")

        ego, vehicle_list = self._find_vehicles(vehicles)

        if ego is None:
            with self._lock:
                self._data = []
            return

        ego_pos = ego.get_transform()

        object_list = vehicle_list + list(walkers)
        object_list = self._sensor_shape(ego, object_list)

        # object_list = utils.get_visible_objects(carla_world, ego, object_list, debug=False)
        perception_objects = self._perception_objects(ego_pos, object_list)
        perception_objects = self._track_objects(perception_objects, time_ns)

        with self._lock:
            self._data = perception_objects

    def listen(self, callback):
        # 数据可以通过 callback 传递

        pass

    def _find_vehicles(
        self, vehicles: Sequence[carla.Vehicle]
    ) -> Tuple[carla.Vehicle, Sequence[carla.Vehicle]]:
        vehicle_list = []
        ego = None
        for vehicle in vehicles:
            if vehicle.attributes["role_name"] == "hero":
                ego = vehicle
            else:
                vehicle_list.append(vehicle)
        return ego, vehicle_list

    def _sensor_shape(
        self, ego: carla.Vehicle, object_list: Sequence[CarlaObject]
    ) -> Sequence[CarlaObject]:
        # sensor roi 区域过滤, sensor 的感知区域模拟
        ego_pos = ego.get_transform()
        return [v for v in object_list if utils.is_in_roi(ego_pos, v.get_location())]

    def _object_occlusion(self):
        pass

    def _perception_objects(
        self, ego_pos, carla_objects: Sequence[CarlaObject]
    ) -> Sequence[ObjectItem]:
        if len(carla_objects) == 0:
            return []

        object_list: Sequence[ObjectItem] = []

        axis_offset = self._rear_axis_center_offset
        new_ego_loc = carla.Location(axis_offset.x, axis_offset.y, axis_offset.z)
        ego_pos.transform(new_ego_loc)
        ego_pos = carla.Transform(new_ego_loc, ego_pos.rotation)

        for carla_object in carla_objects:
            object_item = ObjectItem()

            object_item.id = carla_object.id
            self._set_object_label(object_item, carla_object)
            object_item.type_confidence = 1.0
            object_item.exist_confidence = 1.0
            object_item.occlusion_status = 1

            object_item.track_id = carla_object.id
            object_item.track_age_s = 0.5
            object_item.track_status = 2
            object_item.last_measure_ns = time.time_ns()

            object_item.bbox.x = carla_object.bounding_box.extent.y * 2
            object_item.bbox.y = carla_object.bounding_box.extent.x * 2
            object_item.bbox.z = carla_object.bounding_box.extent.z * 2

            # location 为几何中心点
            (vcs_x, vcs_y, vcs_z), (vcs_r, vcs_p, vcs_yaw) = utils.transform_ccs_to_vcs(
                carla_object.get_transform(), ego_pos
            )
            object_item.location_vcs.x = vcs_x
            object_item.location_vcs.y = vcs_y
            object_item.location_vcs.z = vcs_z

            object_item.rotation_vcs.x = vcs_r
            object_item.rotation_vcs.y = vcs_p
            object_item.rotation_vcs.z = vcs_yaw

            # augule_velocity: todo
            # object_item.rotation_rate_vcs.x
            # object_item.rotation_rate_vcs.y
            # object_item.rotation_rate_vcs.z

            # to vcs, 根据 ego 的 euler 旋转，绝对速度
            velocity_carla = carla_object.get_velocity()
            velocity_vcs_ms = utils.velocity_ccs_to_vcs(ego_pos.rotation, velocity_carla)
            object_item.vel_vcs_ms.x = velocity_vcs_ms[0]
            object_item.vel_vcs_ms.y = velocity_vcs_ms[1]
            object_item.vel_vcs_ms.z = velocity_vcs_ms[2]

            # accl, default 0
            # accl_mss = carla_object.get_acceleration()
            # accl_vcs_mss = utils.accl_ccs_to_vcs(ego_pos.rotation, accl_mss)
            # object_item.vcs_accl_vcs_mss.x = accl_vcs_mss[0]
            # object_item.vcs_accl_vcs_mss.y = accl_vcs_mss[1]
            # object_item.vcs_accl_vcs_mss.z = accl_vcs_mss[2]

            # jerk, default 0

            # 速度方向, 速度为0时和heading一致
            vel_heading = utils.vector_direction(velocity_vcs_ms, vcs_yaw)
            vel_heading_rate = math.radians(-carla_object.get_angular_velocity().z)
            object_item.vel_yaw = vel_heading
            object_item.vel_yaw_rate = vel_heading_rate
            # object_item.motionInfo.relativeVelocity

            object_speed = object_item.vel_vcs_ms.squared_norm_2d()
            object_item.motion_status = 3 if object_speed > 0.1 else 2

            object_list.append(object_item)

        return object_list

    def _track_objects(self, object_list: List[ObjectItem], time_ns: int) -> List[ObjectItem]:
        last_object_map = self._last_obj_map
        object_map: Dict[int, ObjectItem] = {}

        frame_time_delta_s = (time_ns - self._last_frame_ns) * 1e-9
        for object_item in object_list:
            object_item.timestamp_ns = time_ns

            obj_id = object_item.id
            if obj_id in last_object_map:
                object_item.track_age_s = last_object_map[obj_id].track_age_s + frame_time_delta_s
                object_item.track_id = last_object_map[obj_id].track_id
                object_item.last_measure_ns = last_object_map[obj_id].timestamp_ns
            else:
                object_item.track_age_s = frame_time_delta_s
                object_item.track_id = self._next_track_id()
                object_item.last_measure_ns = 0

            object_map[object_item.id] = object_item

        self._last_obj_map = object_map
        self._last_frame_ns = time_ns

        return object_list

    def _next_track_id(self):
        track_id = self._track_id
        self._track_id += 1
        return track_id

    def _set_object_label(self, object_item: ObjectItem, carla_object: CarlaObject) -> None:
        if isinstance(carla_object, carla.Vehicle):
            # carla 中区分各种车型: type_id
            obj_label, obj_sub_type = ObjectClassMapping.get_object_class(carla_object.type_id)
            object_item.label = obj_label
            object_item.sub_type = obj_sub_type

            # light, such as : automobileLightStatus.leftTurn
            # todo
        elif isinstance(carla_object, carla.Walker):
            object_item.label = 1
            object_item.sub_type = 1
            object_item.w_on_bike = False
        else:
            print("object type error")
