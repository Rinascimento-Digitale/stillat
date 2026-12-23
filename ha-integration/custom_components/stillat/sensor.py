"""Sensor entities for Stillat Water."""

from __future__ import annotations

from homeassistant.components.sensor import (
    SensorDeviceClass,
    SensorEntity,
    SensorStateClass,
)
from homeassistant.config_entries import ConfigEntry
from homeassistant.const import UnitOfPressure, UnitOfTemperature, UnitOfVolume, UnitOfVolumeFlowRate
from homeassistant.core import HomeAssistant
from homeassistant.helpers.entity_platform import AddEntitiesCallback
from homeassistant.helpers.update_coordinator import CoordinatorEntity

from . import StillatCoordinator
from .const import DOMAIN


async def async_setup_entry(
    hass: HomeAssistant, entry: ConfigEntry, async_add_entities: AddEntitiesCallback
) -> None:
    coordinator: StillatCoordinator = hass.data[DOMAIN][entry.entry_id]
    async_add_entities(
        [
            StillatFlowSensor(coordinator),
            StillatTotalWaterSensor(coordinator),
            StillatPressureSensor(coordinator),
            StillatWaterTempSensor(coordinator),
        ]
    )


class _StillatBaseSensor(CoordinatorEntity[StillatCoordinator], SensorEntity):
    _attr_has_entity_name = True

    def __init__(self, coordinator: StillatCoordinator, key: str, name: str) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_{key}"
        self._attr_name = name


class StillatFlowSensor(_StillatBaseSensor):
    _attr_device_class = SensorDeviceClass.VOLUME_FLOW_RATE
    _attr_native_unit_of_measurement = UnitOfVolumeFlowRate.LITERS_PER_MINUTE
    _attr_state_class = SensorStateClass.MEASUREMENT

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator, "flow_lpm", "Instantaneous Flow")

    @property
    def native_value(self) -> float:
        return self.coordinator.data.flow_lpm


class StillatTotalWaterSensor(_StillatBaseSensor):
    _attr_device_class = SensorDeviceClass.WATER
    _attr_native_unit_of_measurement = UnitOfVolume.LITERS
    _attr_state_class = SensorStateClass.TOTAL_INCREASING

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator, "total_liters", "Total Water Consumption")

    @property
    def native_value(self) -> float:
        return self.coordinator.data.total_liters


class StillatPressureSensor(_StillatBaseSensor):
    _attr_device_class = SensorDeviceClass.PRESSURE
    _attr_native_unit_of_measurement = UnitOfPressure.BAR
    _attr_state_class = SensorStateClass.MEASUREMENT

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator, "pressure_bar", "Line Pressure")

    @property
    def native_value(self) -> float | None:
        if not self.coordinator.data.pressure_valid:
            return None
        return self.coordinator.data.pressure_bar


class StillatWaterTempSensor(_StillatBaseSensor):
    _attr_device_class = SensorDeviceClass.TEMPERATURE
    _attr_native_unit_of_measurement = UnitOfTemperature.CELSIUS
    _attr_state_class = SensorStateClass.MEASUREMENT

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator, "water_temp_c", "Water Temperature")

    @property
    def native_value(self) -> float:
        return self.coordinator.data.water_temp_c
