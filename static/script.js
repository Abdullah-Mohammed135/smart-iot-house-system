let servo1Timer = null;
let servo2Timer = null;
let rgbTimer = null;

function moveSelector(containerId, selectedButton) {
    const container = document.getElementById(containerId);
    if (!container || !selectedButton) return;

    const slider = container.querySelector(".ios-slider");
    const buttons = container.querySelectorAll(".ios-option");

    buttons.forEach(btn => btn.classList.remove("active"));
    selectedButton.classList.add("active");

    if (!slider) return;

    const containerRect = container.getBoundingClientRect();
    const buttonRect = selectedButton.getBoundingClientRect();

    slider.style.width = `${buttonRect.width}px`;
    slider.style.transform = `translateX(${buttonRect.left - containerRect.left - 6}px)`;
}

function selectButtonByIndex(containerId, index) {
    const container = document.getElementById(containerId);
    if (!container) return;

    const buttons = container.querySelectorAll(".ios-option");
    if (!buttons[index]) return;

    moveSelector(containerId, buttons[index]);
}

async function getJSON(url) {
    const res = await fetch(url, {
        headers: authHeaders()
    });

    if (res.status === 401) {
        logoutJWT();
        throw new Error("Unauthorized");
    }

    if (!res.ok) {
        throw new Error(`HTTP ${res.status}`);
    }

    return await res.json();
}

async function postJSON(url, payload) {
    const res = await fetch(url, {
        method: "POST",
        headers: authHeaders({
            "Content-Type": "application/json"
        }),
        body: JSON.stringify(payload)
    });

    if (res.status === 401) {
        logoutJWT();
        throw new Error("Unauthorized");
    }

    const data = await res.json();

    if (!res.ok || data.success === false) {
        throw new Error(data.error || `HTTP ${res.status}`);
    }

    return data;
}

async function selectMode(mode, btn) {
    moveSelector("modeSelector", btn);

    const autoSection = document.getElementById("autoSection");
    const manualSection = document.getElementById("manualSection");
    const modeStatus = document.getElementById("modeStatus");

    if (mode === "auto") {
        if (autoSection) autoSection.style.display = "grid";
        if (manualSection) manualSection.style.display = "none";
        if (modeStatus) modeStatus.textContent = "Auto mode enabled";
    } else {
        if (autoSection) autoSection.style.display = "none";
        if (manualSection) manualSection.style.display = "grid";
        if (modeStatus) modeStatus.textContent = "Manual mode enabled";
    }

    try {
        await postJSON("/api/mode", {
            auto: mode === "auto" ? 1 : 0
        });
    } catch (error) {
        console.error("Mode update failed:", error);
    }
}

async function selectRelay(state, btn) {
    moveSelector("relaySelector", btn);

    try {
        await postJSON("/api/relay", { state });
    } catch (error) {
        console.error("Relay update failed:", error);
    }
}

async function selectBuzzer(state, btn) {
    moveSelector("buzzerSelector", btn);

    try {
        await postJSON("/api/buzzer", { state });
    } catch (error) {
        console.error("Buzzer update failed:", error);
    }
}

function setServo(servoNumber, value) {
    const angle = parseInt(value, 10);

    if (servoNumber === 1) {
        clearTimeout(servo1Timer);
        servo1Timer = setTimeout(async () => {
            try {
                await postJSON("/api/servo1", { angle });
            } catch (error) {
                console.error("Servo1 update failed:", error);
            }
        }, 80);
    } else {
        clearTimeout(servo2Timer);
        servo2Timer = setTimeout(async () => {
            try {
                await postJSON("/api/servo2", { angle });
            } catch (error) {
                console.error("Servo2 update failed:", error);
            }
        }, 80);
    }
}

function updateRGB() {
    const r = parseInt(document.getElementById("r")?.value || 0, 10);
    const g = parseInt(document.getElementById("g")?.value || 0, 10);
    const b = parseInt(document.getElementById("b")?.value || 0, 10);

    const preview = document.getElementById("colorPreview");
    if (preview) {
        preview.style.background = `rgb(${r}, ${g}, ${b})`;
    }

    clearTimeout(rgbTimer);
    rgbTimer = setTimeout(async () => {
        try {
            await postJSON("/api/rgb", { r, g, b });
        } catch (error) {
            console.error("RGB update failed:", error);
        }
    }, 80);
}

function tempToRGB(temp) {
    let r = 0, g = 255, b = 0;

    if (temp < 25) {
        let d = (25 - temp) * 11;
        d = Math.max(0, Math.min(255, d));
        r = 0;
        g = 255 - d;
        b = d;
    } else if (temp > 25) {
        let d = (temp - 25) * 11;
        d = Math.max(0, Math.min(255, d));
        r = d;
        g = 255 - d;
        b = 0;
    }

    g = Math.max(0, Math.min(255, g));
    return { r, g, b };
}

async function fetchStatus() {
    try {
        const data = await getJSON("/api/status");
        setLiveState(true);

        const tempEl = document.getElementById("temperature");
        const humEl = document.getElementById("humidity");
        const pirEl = document.getElementById("pir");
        const buttonEl = document.getElementById("button");

        if (tempEl) tempEl.textContent = data.temperature ?? "--";
        if (humEl) humEl.textContent = data.humidity ?? "--";
        if (pirEl) pirEl.textContent = Number(data.pir) === 1 ? "Detected" : "No Motion";
        if (buttonEl) buttonEl.textContent = Number(data.button) === 0 ? "Pressed" : "Released";

        const temperatureAuto = document.getElementById("temperatureAuto");
        const humidityAuto = document.getElementById("humidityAuto");
        const pirAuto = document.getElementById("pirAuto");
        const buttonAuto = document.getElementById("buttonAuto");

        if (temperatureAuto) temperatureAuto.textContent = data.temperature ?? "--";
        if (humidityAuto) humidityAuto.textContent = data.humidity ?? "--";
        if (pirAuto) pirAuto.textContent = Number(data.pir) === 1 ? "Detected" : "No Motion";
        if (buttonAuto) buttonAuto.textContent = Number(data.button) === 0 ? "Pressed" : "Released";

        const currentAutoMode = Number(data.auto_mode) === 1;
        const autoSection = document.getElementById("autoSection");
        const manualSection = document.getElementById("manualSection");
        const modeStatus = document.getElementById("modeStatus");

        if (currentAutoMode) {
            selectButtonByIndex("modeSelector", 0);
            if (autoSection) autoSection.style.display = "grid";
            if (manualSection) manualSection.style.display = "none";
            if (modeStatus) modeStatus.textContent = "Auto mode enabled";
        } else {
            selectButtonByIndex("modeSelector", 1);
            if (autoSection) autoSection.style.display = "none";
            if (manualSection) manualSection.style.display = "grid";
            if (modeStatus) modeStatus.textContent = "Manual mode enabled";
        }

        if (typeof data.relay !== "undefined") {
            selectButtonByIndex("relaySelector", Number(data.relay) === 1 ? 0 : 1);
        }

        if (typeof data.buzzer !== "undefined") {
            selectButtonByIndex("buzzerSelector", Number(data.buzzer) === 1 ? 0 : 1);
        }

        const servo1 = document.getElementById("servo1");
        const servo2 = document.getElementById("servo2");

        if (servo1 && typeof data.servo1 !== "undefined") servo1.value = data.servo1;
        if (servo2 && typeof data.servo2 !== "undefined") servo2.value = data.servo2;

        const relayStatus = document.getElementById("relayStatus");
        const buzzerStatus = document.getElementById("buzzerStatus");
        const servo1Angle = document.getElementById("servo1Angle");
        const servo2Angle = document.getElementById("servo2Angle");

        if (relayStatus) relayStatus.textContent = Number(data.relay) === 1 ? "ON" : "OFF";
        if (buzzerStatus) buzzerStatus.textContent = Number(data.buzzer) === 1 ? "ON" : "OFF";
        if (servo1Angle) servo1Angle.textContent = data.servo1 ?? "--";
        if (servo2Angle) servo2Angle.textContent = data.servo2 ?? "--";

        const rgbPreview = document.getElementById("rgbPreview");
        if (rgbPreview && typeof data.temperature !== "undefined") {
            const rgb = tempToRGB(Number(data.temperature));
            rgbPreview.style.background = `rgb(${rgb.r}, ${rgb.g}, ${rgb.b})`;
        }

    } catch (error) {
        console.error("Status fetch failed:", error);
        setLiveState(false);
    }
}

document.addEventListener("DOMContentLoaded", async () => {
    const ok = await verifyLogin();
    if (!ok) return;

    startGlobalLiveMonitor();

    selectButtonByIndex("modeSelector", 0);
    selectButtonByIndex("relaySelector", 0);
    selectButtonByIndex("buzzerSelector", 0);

    const colorPreview = document.getElementById("colorPreview");
    if (colorPreview) {
        colorPreview.style.background = "rgb(0,0,0)";
    }

    await fetchStatus();
    setInterval(fetchStatus, 2000);
});