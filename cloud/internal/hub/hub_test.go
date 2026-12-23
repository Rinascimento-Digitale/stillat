package hub

import (
	"encoding/json"
	"testing"
)

func TestHubAuthStateAndCommand(t *testing.T) {
	h := New(map[string]string{"stillat-01": "secret-tok"})

	if _, err := h.Connect("stillat-01", "wrong"); err == nil {
		t.Fatal("expected unauthorized error")
	}

	ch, err := h.Connect("stillat-01", "secret-tok")
	if err != nil {
		t.Fatalf("unexpected connect error: %v", err)
	}

	ok := h.UpdateState("stillat-01", ch, DeviceState{
		Sensor:        "ultrasonic_uart",
		Connected:     true,
		ValveState:    "open",
		FlowLPM:       4.25,
		PressureBar:   3.4,
		PressureValid: true,
		Alert:         "none",
	})
	if !ok {
		t.Fatal("expected state update to succeed")
	}

	devs := h.ListDevices()
	if len(devs) != 1 || devs[0].FlowLPM != 4.25 || !devs[0].Online {
		t.Fatalf("unexpected device list: %+v", devs)
	}

	action := "close"
	if err := h.SendCommand("stillat-01", Command{Valve: &action}); err != nil {
		t.Fatalf("unexpected command error: %v", err)
	}
	raw := <-ch
	var decoded Command
	if err := json.Unmarshal(raw, &decoded); err != nil {
		t.Fatalf("failed to unmarshal command: %v", err)
	}
	if decoded.Valve == nil || *decoded.Valve != "close" {
		t.Fatalf("unexpected command payload: %+v", decoded)
	}

	h.Disconnect("stillat-01", ch)
	if err := h.SendCommand("stillat-01", Command{Valve: &action}); err != ErrDeviceOffline {
		t.Fatalf("expected ErrDeviceOffline, got %v", err)
	}
}
