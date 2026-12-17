#pragma once

#include "esphome/components/daikin_rotex_can/persistent_value.h"
#include "esphome/components/daikin_rotex_can/entity_manager.h"
#include "esphome/components/daikin_rotex_can/sensors.h"
#include "esphome/components/daikin_rotex_can/scheduler.h"
#include "esphome/components/daikin_rotex_can/pid.h"
#include "esphome/components/canbus/canbus.h"
#include "esphome/core/component.h"
#include "esphome/core/version.h"
#include <list>
#include <vector>

namespace esphome {
namespace daikin_rotex_can {

class DaikinRotexCanComponent: public Component, public SensorAccessor, public IAccessor {
    struct MaxSpread {
        float tvbh_tv;
        float tvbh_tr;
    };

    struct TvTvBHTrOffset {
        float tv;
        float tvbh;
        float tr;
    };

    class ErrorDetection {
    public:
        ErrorDetection(uint32_t detection_time_ms, bool m_stop_detection_in_good_case);
        bool handle_error_detection(bool is_error_state);
        bool is_good_case_detected() const { return m_good_case_detected; }
        uint32_t get_error_detection_timestamp() const { return m_error_timestamp; }
        void reset_good_case();

    private:
        uint32_t m_error_timestamp;
        uint32_t m_detection_time_ms;
        bool m_good_case_detected;
        bool m_stop_detection_in_good_case;
    };
public:
    DaikinRotexCanComponent();
    void setup() override;
    void loop() override;
    void dump_config() override;

    void set_canbus(esphome::canbus::Canbus* pCanbus);
    void set_update_interval(uint16_t seconds) {} // dummy
    void set_project_git_hash(text_sensor::TextSensor* pSensor, std::string const& hash);
    void set_thermal_power_sensor(CanSensor* pSensor);
    void set_thermal_power_sensor_raw(CanSensor* pSensor);
    void set_temperature_spread(CanSensor* pSensor);
    void set_temperature_spread_raw(CanSensor* pSensor);
    void set_tv_tvbh_delta(CanSensor* pSensor);
    void set_tvbh_tr_delta(CanSensor* pSensor);
    void set_vorlauf_soll_tv_delta(CanSensor* pSensor);
    void set_max_spread(float tvbh_tv, float tvbh_tr);
    void set_tv_tvbh_tr_offset(float tv_offset, float tvbh_offset, float tr_offset);
    void add_entity(TEntity* pEntity);
    void set_supply_setpoint_regulated(number::Number* pNumber);
    void set_delay_between_requests(uint16_t milliseconds);
    void set_manifest_action_name(const char* action_name);
    void add_manifest_page(const char* page);

    void on_post_handle(TEntity* pRequest, TEntity::TVariant const& current, TEntity::TVariant const& previous);

    // Texts
    virtual void custom_request(std::string const& value) override;

    // Buttons
    virtual void dhw_run() override;
    virtual void dump() override;

    // CustomCanNumbers
    void on_custom_number(number::Number& number, float value);

    // IAccessor
    virtual float get_sensor_value(std::string const& sensor_id) const override;
    virtual float get_number_value(std::string const& sensor_id) const override;

    void handle(uint32_t can_id, std::vector<uint8_t> const& data);

    void update_thermal_power();
    void update_temperature_spread();

private:

#if ESPHOME_VERSION_CODE < VERSION_CODE(2026, 12, 0)
    using TCanbusAutomation = esphome::Automation<std::vector<uint8_t>, uint32_t, bool>;
    using TCanbusAction = esphome::Action<std::vector<uint8_t>, uint32_t, bool>;

    class MyAction : public TCanbusAction {
    public:
        MyAction(DaikinRotexCanComponent* pParent): m_pParent(pParent) {}
    protected:
        virtual void play(const std::vector<uint8_t>& data, const uint32_t& can_id, const bool& remote_transmission_request) override {
            m_pParent->handle(can_id, data);
        }
    private:
        DaikinRotexCanComponent* m_pParent;
    };
#endif

    void updateState(std::string const& id);
    bool on_custom_select(std::string const& id, uint16_t value);
    void disable_optimized_defrosting();
    void on_betriebsart(TEntity::TVariant const& current, TEntity::TVariant const& previous);
    void on_betriebsmodus(TEntity::TVariant const& current, TEntity::TVariant const& previous);

    bool is_command_set(TMessage const&);
    static bool is_modus_heating(std::string const& modus);
    std::string recalculate_state(EntityBase* pEntity, std::string const& new_state);
    void update_supply_setpoint_regulated();

    esphome::daikin_rotex_can::TEntityManager m_entity_manager;
#if ESPHOME_VERSION_CODE < VERSION_CODE(2026, 12, 0)
    std::shared_ptr<esphome::canbus::CanbusTrigger> m_canbus_trigger;
    std::shared_ptr<TCanbusAutomation> m_canbus_automation;
    std::shared_ptr<MyAction> m_canbus_action;
#endif

    PersistentValue<bool> m_optimized_defrosting;
    std::string m_betriebsmodus_before_dhw_and_defrosting;
    text_sensor::TextSensor* m_project_git_hash_sensor;
    std::string m_project_git_hash;
    esphome::canbus::Canbus* m_pCanbus;

    CanSensor* m_thermal_power_sensor;
    CanSensor* m_thermal_power_raw_sensor;
    CanSensor* m_temperature_spread_sensor;
    CanSensor* m_temperature_spread_raw_sensor;
    CanSensor* m_tv_tvbh_delta_sensor;
    CanSensor* m_tvbh_tr_delta_sensor;
    CanSensor* m_vorlauf_soll_tv_delta;
    MaxSpread m_max_spread;
    TvTvBHTrOffset m_tv_tvbh_tr_offset;
    ErrorDetection m_mixer_error_detection;
    ErrorDetection m_bpv_error_detection;
    ErrorDetection m_spread_error_detection;
    ErrorDetection m_dhw_error_detection;
    number::Number* m_supply_setpoint_regulated;
    uint32_t m_last_supply_setpoint_regulated_ts;
    CallHandle m_dhw_set_back_temp_handle;
    const char* m_manifest_action_name = nullptr;
    std::vector<const char*> m_manifest_pages;
};

inline void DaikinRotexCanComponent::set_canbus(esphome::canbus::Canbus* pCanbus) {
    m_entity_manager.setCanbus(pCanbus);
    m_pCanbus = pCanbus;

#if ESPHOME_VERSION_CODE >= VERSION_CODE(2026, 12, 0)
    // ESPHome 2026.12 has no canbus::CanbusTrigger / Canbus::add_trigger() any more.
    // Listen to all standard-id frames, as the trigger below (can_id 0, mask 0, no extended id) does.
    pCanbus->add_frame_callback([this](const esphome::canbus::CanFrame& frame) {
        if (frame.use_extended_id) {
            return;
        }
        const uint8_t length = frame.payload_length();
        this->handle(frame.can_id, std::vector<uint8_t>(frame.data, frame.data + length));
    });
#else
    m_canbus_trigger = std::make_shared<esphome::canbus::CanbusTrigger>(pCanbus, 0, 0, false); // Listen to all can messages
    m_canbus_automation = std::make_shared<TCanbusAutomation>(m_canbus_trigger.get());
    m_canbus_action = std::make_shared<MyAction>(this);
    m_canbus_automation->add_action(m_canbus_action.get());
    pCanbus->add_trigger(m_canbus_trigger.get());
#endif
}

inline void DaikinRotexCanComponent::set_project_git_hash(text_sensor::TextSensor* pSensor, std::string const& hash) {
    m_project_git_hash_sensor = pSensor;
    m_project_git_hash = hash;
}

inline void DaikinRotexCanComponent::set_thermal_power_sensor(CanSensor* pSensor) {
    m_thermal_power_sensor = pSensor;
    pSensor->set_smooth(true);
}

inline void DaikinRotexCanComponent::set_thermal_power_sensor_raw(CanSensor* pSensor) {
    m_thermal_power_raw_sensor = pSensor;
}

inline void DaikinRotexCanComponent::set_temperature_spread(CanSensor* pSensor) {
    m_temperature_spread_sensor = pSensor;
    pSensor->set_smooth(true);
    pSensor->set_logging(true);
}

inline void DaikinRotexCanComponent::set_temperature_spread_raw(CanSensor* pSensor) {
    m_temperature_spread_raw_sensor = pSensor;
}

inline void DaikinRotexCanComponent::set_tv_tvbh_delta(CanSensor* pSensor) {
    m_tv_tvbh_delta_sensor = pSensor;
}

inline void DaikinRotexCanComponent::set_tvbh_tr_delta(CanSensor* pSensor) {
    m_tvbh_tr_delta_sensor = pSensor;
}

inline void DaikinRotexCanComponent::set_vorlauf_soll_tv_delta(CanSensor* pSensor) {
    m_vorlauf_soll_tv_delta = pSensor;
}

inline void DaikinRotexCanComponent::set_max_spread(float tvbh_tv, float tvbh_tr) {
    m_max_spread = { tvbh_tv, tvbh_tr };
}

inline void DaikinRotexCanComponent::set_tv_tvbh_tr_offset(float tv_offset, float tvbh_offset, float tr_offset) {
    m_tv_tvbh_tr_offset = { tv_offset, tvbh_offset, tr_offset };
}

inline void DaikinRotexCanComponent::add_entity(TEntity* pEntity) {
    m_entity_manager.add(pEntity);
}

inline void DaikinRotexCanComponent::set_supply_setpoint_regulated(number::Number* pNumber) {
    m_supply_setpoint_regulated = pNumber;
}

inline void DaikinRotexCanComponent::set_delay_between_requests(uint16_t milliseconds) {
    m_entity_manager.set_delay_between_requests(milliseconds);
}

inline void DaikinRotexCanComponent::set_manifest_action_name(const char* action_name) {
    m_manifest_action_name = action_name;
}

inline void DaikinRotexCanComponent::add_manifest_page(const char* page) {
    m_manifest_pages.push_back(page);
}
    

} // namespace daikin_rotex_can
} // namespace esphome