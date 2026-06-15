# Copyright 2025, AIMOTIVE
#
# This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
# express license under which they were provided to you ("License"), either under End User License Agreement,
# or Software License Agreement for the use of aiSim as the case may be.

# A callback function for viewport camera, that renders the received images using SDL
# -----------------------------------------------------------------------------------------------------------

import numpy as np
import threading
import sdl2
import sdl2.ext
import ctypes
from sdl2.events import SDL_WaitEvent, SDL_Event


# Global variable that stores the current image object. sdl_render_image_callback sets the value and sdl_render_thread renders it.
# This variable is modified and accessed by different threads. No mutexes are used, as the operations performed are atomic.
g_image = None
# Custom SDL event type used for rendering.
RENDER_EVENT = sdl2.SDL_RegisterEvents(1)

g_render_thread = None
g_runner_object = None

# This callback function is passed to the viewport_camera proxy. The server calls this function at every viewport_camera capture and passes the CameraMessage.
def sdl_render_image_callback(camera_message):
    global g_image, g_render_thread
    try:
        # sdl_render_thread is started if it is the first time the function is called.
        if g_image is None:
            g_render_thread = threading.Thread(target=sdl_render_thread, args=[camera_message.m_color_image.m_width, camera_message.m_color_image.m_height], daemon=True)
            g_render_thread.start()

        # m_data is accessible with the pybind11 Buffer protocol. More information here: https://pybind11.readthedocs.io/en/stable/advanced/pycpp/numpy.html
        data_arr = np.array(camera_message.m_color_image.m_data, dtype=np.uint8)
        data_arr = data_arr.reshape((camera_message.m_color_image.m_height, camera_message.m_color_image.m_width, 4))
        # Swap the first and last channels (Blue and Red).
        g_image = data_arr[..., [2, 1, 0, 3]]

        # New RENDER_EVENT is pushed. RENDER_EVENT triggers the g_image to be copied to the SDL window, and the window to be refreshed.
        sdl2.SDL_PushEvent(SDL_Event(type=RENDER_EVENT))
    except Exception as e:
        g_runner_object.print(f"Error in image callback: {e}\n")


# This function is started on a new thread. It is responsible for the SDL main loop and rendering the g_image to the window.
def sdl_render_thread(window_width, windows_height):
        sdl2.ext.init(video=True)
        sdl_window = sdl2.ext.Window("Viewport Camera", size=(window_width, windows_height))
        sdl_window.show()
        window_surface = sdl_window.get_surface()

        while  not g_runner_object.simulation_finished:
            try:
                event = SDL_Event()
                if SDL_WaitEvent(ctypes.byref(event)) == 0:
                    g_runner_object.print("SDL Error: " + sdl2.SDL_GetError())
                if event.type == sdl2.SDL_QUIT:
                    break
                if event.type == sdl2.SDL_WINDOWEVENT:
                    window_surface = sdl_window.get_surface()
                if event.type == RENDER_EVENT:
                    np.copyto(sdl2.ext.pixels3d(window_surface, transpose=False), g_image)
                    sdl_window.refresh()
            except Exception as e:
                g_runner_object.print(f"Error updating SDL surface: {e}\n")

        if g_runner_object:
            g_runner_object.stop()


def close_render_thread():
    if g_render_thread and g_render_thread.is_alive():
        g_render_thread.join()
