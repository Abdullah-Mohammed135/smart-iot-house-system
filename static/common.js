const API_BASE = "/api";

function getToken() {
    return localStorage.getItem("token");
}

function authHeaders(extra = {}) {
    const token = getToken();
    return {
        ...extra,
        "Authorization": "Bearer " + token
    };
}

function logoutJWT() {
    localStorage.removeItem("token");
    window.location.href = "/login";
}

async function verifyLogin() {
    const token = getToken();

    if (!token) {
        window.location.href = "/login";
        return false;
    }

    try {
        const res = await fetch(`${API_BASE}/verify`, {
            headers: authHeaders()
        });

        if (!res.ok) {
            logoutJWT();
            return false;
        }

        return true;
    } catch (error) {
        logoutJWT();
        return false;
    }
}

function setLiveState(isOnline) {
    const chips = document.querySelectorAll("[data-live-chip]");
    const texts = document.querySelectorAll("[data-live-text]");

    chips.forEach(chip => {
        chip.classList.remove("offline");
        if (!isOnline) chip.classList.add("offline");
    });

    texts.forEach(text => {
        text.textContent = isOnline ? "Live" : "Offline";
    });
}

async function checkEsp32Live() {
    try {
        const res = await fetch(`${API_BASE}/status`, {
            headers: authHeaders()
        });

        if (res.status === 401) {
            logoutJWT();
            return false;
        }

        if (!res.ok) {
            setLiveState(false);
            return false;
        }

        setLiveState(true);
        return true;
    } catch (error) {
        setLiveState(false);
        return false;
    }
}

function startGlobalLiveMonitor(intervalMs = 1000) {
    checkEsp32Live();

    setInterval(() => {
        checkEsp32Live();
    }, intervalMs);

    window.addEventListener("offline", () => setLiveState(false));
    window.addEventListener("online", () => checkEsp32Live());
}