/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <exporter_application.h>
#include "sensor_export_lib/png_image_export.h"

#pragma once

/// @brief Export task that exports radar messages
class PNGCameraExportTask : public aim::sim::exporter_application::ExportTaskBase
{
public:
    using aim::sim::exporter_application::ExportTaskBase::ExportTaskBase;

    static constexpr std::string_view s_name = "camera_png";  ///< Export task name

    /// @brief Export the message, at each export step save the image
    /// @param msg_ptr Message to export
    bool Export(void* msg_ptr) override
    {
        auto& msg = *static_cast<aim::sim::sensors::camera::interface::ColorImageMessage*>(msg_ptr);
        std::vector<uint8_t> image = SaveColorPNG(msg.m_color_image);
        WriteToFile(image, msg.m_sequence_number);

        return true;
    }
};
