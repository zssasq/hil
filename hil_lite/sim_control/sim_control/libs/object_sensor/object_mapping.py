from typing import Dict, Tuple

# https://ones.ainewera.com/wiki/#/team/Ttz6FJha/space/WhwFvNhM/page/Dy5eG2pV


class ObjectClassMapping:

    ObjectClass: Dict[str, Tuple[int, int]] = {
        # int16 VEHICLE_CAR=3
        "vehicle.audi.a2": (2, 3),
        "vehicle.audi.etron": (2, 3),
        "vehicle.audi.tt": (2, 3),
        "vehicle.bmw.grandtourer": (2, 3),
        "vehicle.chevrolet.impala": (2, 3),
        "vehicle.citroen.c3": (2, 3),
        "vehicle.dodge.charger_police": (2, 3),
        "vehicle.ford.mustang": (2, 3),
        "vehicle.jeep.wrangler_rubicon": (2, 3),
        "vehicle.lincoln.mkz_2017": (2, 3),
        "vehicle.mercedes.coupe": (2, 3),
        "vehicle.micro.microlino": (2, 3),
        "vehicle.mini.cooper_s": (2, 3),
        "vehicle.nissan.micra": (2, 3),
        "vehicle.nissan.patrol": (2, 3),
        "vehicle.seat.leon": (2, 3),
        "vehicle.tesla.model3": (2, 3),
        "vehicle.toyota.prius": (2, 3),
        "vehicle.dodge.charger_2020": (2, 3),
        "vehicle.lincoln.mkz_2020": (2, 3),
        "vehicle.mercedes.coupe_2020": (2, 3),
        "vehicle.mini.cooper_s_2021": (2, 3),
        "vehicle.nissan.patrol_2021": (2, 3),
        # int16 VEHICLE_VAN=5
        "vehicle.volkswagen.t2": (2, 5),
        "vehicle.volkswagen.t2_2021": (2, 5),
        "vehicle.mercedes.sprinter": (2, 5),
        # int16 VEHICLE_TRUCK=6
        "vehicle.carlamotors.carlacola": (2, 6),
        "vehicle.tesla.cybertruck": (2, 6),
        # int16 VEHICLE_TAXI=9
        "vehicle.ford.crown": (2, 9),
        # int16 VEHICLE_EMERGENCY=10
        "vehicle.dodge.charger_police_2020": (2, 10),
        "vehicle.carlamotors.firetruck": (2, 10),
        "vehicle.ford.ambulance": (2, 10),
        # int16 BIKE=14
        # int16 NO_PERSON_VEHICLE=15
        # int16 BIKE_BICYCLE=16
        # int16 BIKE_BIKEBIG=17
        # int16 BIKE_BIKESMALL=18
        "vehicle.bh.crossbike": (14, 16),
        "vehicle.diamondback.century": (14, 16),
        "vehicle.gazelle.omafiets": (14, 16),
        # motorcycle
        "vehicle.vespa.zx125": (14, 17),
        "vehicle.harley-davidson.low_rider": (14, 17),
        "vehicle.kawasaki.ninja": (14, 17),
        "vehicle.yamaha.yzf": (14, 17),
    }

    @classmethod
    def get_object_class(cls, type_id: str) -> Tuple[int, int]:
        return cls.ObjectClass.get(type_id, (0, 0))
