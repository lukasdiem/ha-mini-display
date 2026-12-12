"""ZHA quirk for ha-mini-display.

Copy this file into your ZHA custom quirks folder (see docs/setup.md) and
restart Home Assistant. The display then shows up with one entity per value
below, so automations can drive it with plain number, switch and select
actions.

The attribute ids mirror firmware/components/zigbee/include/hamd/zigbee/
attributes.hpp. Append only; never renumber.
"""

from __future__ import annotations

from typing import Final

from zigpy.quirks import CustomCluster
import zigpy.types as t
from zigpy.zcl.foundation import BaseAttributeDefs, ZCLAttributeDef

from zhaquirks.builder import PERCENTAGE, EntityType, QuirkBuilder, UnitOfPower, UnitOfTime

MANUFACTURER: Final = "ha-mini-display"
MODEL: Final = "HAMD-C6-147"
CLUSTER_ID: Final = 0xFC00

# Minutes or watts; this value means "machine off" or "unknown".
IDLE: Final = 0xFFFF


class AlertKind(t.enum8):
    """What the alert is about. Picks the icon and the text."""

    Generic = 0x00
    Range_hood = 0x01


class DefaultApp(t.enum8):
    """Shown when no alert or other app needs the screen."""

    Clock = 0x00
    Laundry = 0x03
    Kitchen_timer = 0x04


class Language(t.enum8):
    """Display language."""

    English = 0x00
    German = 0x01


class TimeFormat(t.enum8):
    """Clock format."""

    Hours_24 = 0x00
    Hours_12 = 0x01


class ClockFace(t.enum8):
    """Clock face. More faces are appended here as they ship."""

    Stack = 0x00


class MiniDisplayCluster(CustomCluster):
    """Manufacturer cluster that holds everything the display shows."""

    cluster_id: Final = CLUSTER_ID
    name: Final = "Mini display"
    ep_attribute: Final = "mini_display"

    class AttributeDefs(BaseAttributeDefs):
        """Sent without a manufacturer code, as the firmware expects."""

        alert_active: Final = ZCLAttributeDef(id=0x0000, type=t.Bool, manufacturer_code=None)
        alert_kind: Final = ZCLAttributeDef(id=0x0001, type=AlertKind, manufacturer_code=None)
        alert_power: Final = ZCLAttributeDef(id=0x0003, type=t.uint16_t, manufacturer_code=None)
        washer_remaining: Final = ZCLAttributeDef(id=0x0010, type=t.uint16_t, manufacturer_code=None)
        dryer_remaining: Final = ZCLAttributeDef(id=0x0011, type=t.uint16_t, manufacturer_code=None)
        clock_face: Final = ZCLAttributeDef(id=0x0020, type=ClockFace, manufacturer_code=None)
        brightness: Final = ZCLAttributeDef(id=0x0021, type=t.uint8_t, manufacturer_code=None)
        default_app: Final = ZCLAttributeDef(id=0x0023, type=DefaultApp, manufacturer_code=None)
        language: Final = ZCLAttributeDef(id=0x002A, type=Language, manufacturer_code=None)
        time_format: Final = ZCLAttributeDef(id=0x002B, type=TimeFormat, manufacturer_code=None)
        timer_start: Final = ZCLAttributeDef(id=0x0050, type=t.uint16_t, manufacturer_code=None)
        windows_open: Final = ZCLAttributeDef(id=0x0060, type=t.uint8_t, manufacturer_code=None)
        window_remind_after: Final = ZCLAttributeDef(id=0x0061, type=t.uint8_t, manufacturer_code=None)


_ATTR = MiniDisplayCluster.AttributeDefs

(
    QuirkBuilder(MANUFACTURER, MODEL)
    .adds(MiniDisplayCluster)
    # Live values, set by automations
    .switch(
        _ATTR.alert_active.name,
        CLUSTER_ID,
        entity_type=EntityType.STANDARD,
        translation_key="alert_active",
        fallback_name="Alert",
    )
    .enum(
        _ATTR.alert_kind.name,
        AlertKind,
        CLUSTER_ID,
        entity_type=EntityType.STANDARD,
        translation_key="alert_kind",
        fallback_name="Alert kind",
    )
    .number(
        _ATTR.alert_power.name,
        CLUSTER_ID,
        min_value=0,
        max_value=IDLE,
        step=1,
        unit=UnitOfPower.WATT,
        mode="box",
        entity_type=EntityType.STANDARD,
        translation_key="alert_power",
        fallback_name="Alert power",
    )
    .number(
        _ATTR.washer_remaining.name,
        CLUSTER_ID,
        min_value=0,
        max_value=IDLE,
        step=1,
        unit=UnitOfTime.MINUTES,
        mode="box",
        entity_type=EntityType.STANDARD,
        translation_key="washer_remaining",
        fallback_name="Washer remaining",
    )
    .number(
        _ATTR.dryer_remaining.name,
        CLUSTER_ID,
        min_value=0,
        max_value=IDLE,
        step=1,
        unit=UnitOfTime.MINUTES,
        mode="box",
        entity_type=EntityType.STANDARD,
        translation_key="dryer_remaining",
        fallback_name="Dryer remaining",
    )
    .number(
        _ATTR.timer_start.name,
        CLUSTER_ID,
        min_value=0,
        max_value=5999,
        step=1,
        unit=UnitOfTime.SECONDS,
        mode="box",
        entity_type=EntityType.STANDARD,
        translation_key="timer_start",
        fallback_name="Start kitchen timer",
    )
    .number(
        _ATTR.windows_open.name,
        CLUSTER_ID,
        min_value=0,
        max_value=255,
        step=1,
        mode="box",
        entity_type=EntityType.STANDARD,
        translation_key="windows_open",
        fallback_name="Windows open",
    )
    # Settings
    .number(
        _ATTR.brightness.name,
        CLUSTER_ID,
        min_value=5,
        max_value=100,
        step=1,
        unit=PERCENTAGE,
        translation_key="brightness",
        fallback_name="Brightness",
    )
    .enum(
        _ATTR.clock_face.name,
        ClockFace,
        CLUSTER_ID,
        translation_key="clock_face",
        fallback_name="Clock face",
    )
    .enum(
        _ATTR.default_app.name,
        DefaultApp,
        CLUSTER_ID,
        translation_key="default_app",
        fallback_name="Default app",
    )
    .enum(
        _ATTR.language.name,
        Language,
        CLUSTER_ID,
        translation_key="language",
        fallback_name="Language",
    )
    .enum(
        _ATTR.time_format.name,
        TimeFormat,
        CLUSTER_ID,
        translation_key="time_format",
        fallback_name="Time format",
    )
    .number(
        _ATTR.window_remind_after.name,
        CLUSTER_ID,
        min_value=1,
        max_value=120,
        step=1,
        unit=UnitOfTime.MINUTES,
        translation_key="window_remind_after",
        fallback_name="Window reminder after",
    )
    .add_to_registry()
)
