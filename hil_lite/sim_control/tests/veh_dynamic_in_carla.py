import carla
import random
import pygame
import numpy as np
import time
import threading
from sim_control.vehicle_dynamic.actuator_model import ActuatorModel
from sim_control.vehicle_dynamic.can_model import CANModel


def main():

    client = carla.Client("localhost", 2000)
    world = client.get_world()

    blueprint_library = world.get_blueprint_library()
    vehicle_bp = blueprint_library.filter("*vehicle*")
    vehicle_bp_ego = blueprint_library.filter("vehicle.mercedes.coupe_2020")
    spawn_points = world.get_map().get_spawn_points()

    # ego_vehicle = world.spawn_actor(random.choice(vehicle_bp), random.choice(spawn_points))
    ego_vehicle = world.spawn_actor(vehicle_bp_ego[0], random.choice(spawn_points))
    ego_vehicle.set_autopilot(True)

    client.set_timeout(10.0)

    try:
        ego_actuator_model = ActuatorModel(ego_vehicle, None)
        can_model = CANModel(None)
        ego_actuator_model.can_thread = can_model
        can_model.actuator_thread = ego_actuator_model

        ego_actuator_model.start()
        can_model.start()

        print("started")
    except:
        print("[ EXPECTION ] Unable to setup threads")

    # if controller.parse_events(client, world, clock, args.sync):
    #             if controller.aeb():
    #                brake_deep  = xxxx( g  brake)

    ## Camera and visualization
    camera_trans = carla.Transform(carla.Location(x=-5, z=3), carla.Rotation(pitch=-20))
    camera_bp = world.get_blueprint_library().find("sensor.camera.rgb")
    camera = world.spawn_actor(camera_bp, camera_trans, attach_to=ego_vehicle)

    camera.listen(lambda image: pygame_callback(image, renderObject))

    class RenderObject(object):
        def __init__(self, width, height):
            init_img = np.random.randint(0, 255, (height, width, 3), dtype="uint8")
            self.surface = pygame.surfarray.make_surface(init_img.swapaxes(0, 1))

    def pygame_callback(data, obj):
        img = np.reshape(np.copy(data.raw_data), (data.height, data.width, 4))
        img = img[:, :, :3]
        img = img[:, :, ::-1]
        obj.surface = pygame.surfarray.make_surface(img.swapaxes(0, 1))

    image_w = camera_bp.get_attribute("image_size_x").as_int()
    image_h = camera_bp.get_attribute("image_size_y").as_int()

    renderObject = RenderObject(image_w, image_h)

    pygame.init()
    gameDisplay = pygame.display.set_mode((image_w, image_h), pygame.HWSURFACE | pygame.DOUBLEBUF)
    gameDisplay.fill((0, 0, 0))
    gameDisplay.blit(renderObject.surface, (0, 0))
    pygame.display.flip()

    # Game loop
    crashed = False

    while not crashed:
        # Advance the simulation time
        world.tick()
        # Update the display
        gameDisplay.blit(renderObject.surface, (0, 0))
        pygame.display.flip()
        # Process the current control state
        # controlObject.process_control()
        # Collect key press events
        for event in pygame.event.get():
            # If the window is closed, break the while loop
            if event.type == pygame.QUIT:
                crashed = True

            # Parse effect of key press event on control state
            # controlObject.parse_control(event)
            if event.type == pygame.KEYUP:
                # TAB key switches vehicle
                if event.key == pygame.K_TAB:
                    ego_vehicle.set_autopilot(True)
                    ego_vehicle = random.choice(vehicles)
                    # Ensure vehicle is still alive (might have been destroyed)
                    if ego_vehicle.is_alive:
                        # Stop and remove the camera
                        camera.stop()
                        camera.destroy()

                        # Spawn new camera and attach to new vehicle
                        # controlObject = ControlObject(ego_vehicle)
                        camera = world.spawn_actor(camera_bp, camera_trans, attach_to=ego_vehicle)
                        camera.listen(lambda image: pygame_callback(image, renderObject))

                        # Update PyGame window
                        gameDisplay.fill((0, 0, 0))
                        gameDisplay.blit(renderObject.surface, (0, 0))
                        pygame.display.flip()
        time.sleep(0.01)
        # print(global_vars.global_var1)

    # ego_actuator_model.join()
    # can_model.join()

    # Stop camera and quit PyGame after exiting game loop
    camera.stop()
    pygame.quit()

    # def get_test_info(vehicle):
    #     while True:
    #         gear = vehicle.get_control().gear
    #         print(f"gear: {gear}")
    #         time.sleep(0.5)

    # test_thread = threading.Thread(target=get_test_info,args=(ego_vehicle,))
    # test_thread.start()

    # ego_actuator_model = VehicleDynamics(ego_vehicle)
    # steer_thread = threading.Thread(target=ego_actuator_model.get_carla_ego_steeringangularspeed)
    # steer_thread.start()

    # info_thread.join()


if __name__ == "__main__":
    main()
