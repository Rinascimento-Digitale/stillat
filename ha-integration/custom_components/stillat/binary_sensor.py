"""Binary sensors for Stillat Water alerts."""

from __future__ import annotations

from homeassistant.components.binary_sensor import (
    BinarySensorDeviceClass,
    BinarySensorEntity,
)
from homeassistant.config_entries import ConfigEntry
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
            StillatLeakAlertBinarySensor(coordinator),
            StillatFloorProbeBinarySensor(coordinator),
        ]
    )


class StillatLeakAlertBinarySensor(CoordinatorEntity[StillatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.MOISTURE
    _attr_has_entity_name = True
    _attr_name = "Leak Alert"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_leak_alert"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.alert != "none"

    @property
    def extra_state_attributes(self) -> dict[str, object]:
        return {
            "alert_type": self.coordinator.data.alert,
            "micro_leak_test": self.coordinator.data.micro_leak_test,
            "last_test_drop_bar": self.coordinator.data.last_test_drop_bar,
        }


class StillatFloorProbeBinarySensor(CoordinatorEntity[StillatCoordinator], BinarySensorEntity):
    _attr_device_class = BinarySensorDeviceClass.MOISTURE
    _attr_has_entity_name = True
    _attr_name = "Floor Leak Probe"

    def __init__(self, coordinator: StillatCoordinator) -> None:
        super().__init__(coordinator)
        self._attr_unique_id = f"{coordinator.data.device_id}_floor_leak"

    @property
    def is_on(self) -> bool:
        return self.coordinator.data.floor_leak
