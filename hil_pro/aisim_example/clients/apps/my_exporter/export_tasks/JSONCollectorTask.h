/*
Copyright 2025, AIMOTIVE

This software is aiMotive Kft ("AIMOTIVE") copyrighted materials, and your use is governed by the
express license under which they were provided to you ("License"), either under End User License Agreement,
or Software License Agreement for the use of aiSim as the case may be.
*/

#include <exporter_application.h>

#pragma once

/// @brief Export task that collects messages and exports them
template <class MsgType>
class JsonCollectorTask : public aim::sim::exporter_application::IExportTask
{
public:
    using JsonBuffer = std::vector<nlohmann::json>;
    static constexpr std::string_view s_name = "json_export";  ///< Export task name
    /// @brief Constructor
    /// @param json_buffer Buffer to store the messages
    /// @note ExportTask derived from IExportTask can have custom constructors
    JsonCollectorTask(JsonBuffer& json_buffer)
        : m_json_buffer(json_buffer)
        , m_task_name(s_name)
    {
    }

    /// @brief Export the message, at each export step fill the buffer
    /// @param msg_ptr Message to export
    bool Export(void* msg_ptr) override
    {
        std::lock_guard<std::mutex> lock{ m_buffer_writer_mutex };
        auto msg = static_cast<MsgType*>(msg_ptr);
        nlohmann::json radar_json;
        radar_json["vehicle_name"] = msg->m_vehicle_name;
        radar_json["sensor_name"] = msg->m_name;
        radar_json["sequence_number"] = msg->m_sequence_number;
        m_json_buffer.push_back(radar_json);

        return true;
    }

    /// @brief Returns the task name
    /// @return Task name
    virtual const std::string& GetName() const override
    {
        return m_task_name;
    }

private:
    JsonBuffer& m_json_buffer;         ///< Buffer to store the messages
    std::mutex m_buffer_writer_mutex;  ///< Mutex to protect the buffer
    std::string m_task_name;           ///< Task name
};
