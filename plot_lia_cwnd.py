import csv
from collections import defaultdict
import matplotlib.pyplot as plt

data = defaultdict(lambda: {
    "time": [],
    "cwnd": [],
    "event": []
})

with open("lia_cwnd_events.csv", "r") as f:
    reader = csv.DictReader(f)

    for row in reader:
        subflow = int(row["subflow"])
        time = float(row["time"])
        cwnd_packets = float(row["newCwndPackets"])
        event = row["event"]

        data[subflow]["time"].append(time)
        data[subflow]["cwnd"].append(cwnd_packets)
        data[subflow]["event"].append(event)


# ============================================================
# 1. Do thi sach: chi ve cwnd cua tung subflow
# ============================================================

plt.figure(figsize=(12, 5))

for subflow in sorted(data.keys()):
    plt.plot(
        data[subflow]["time"],
        data[subflow]["cwnd"],
        linewidth=1.4,
        label="Subflow {}".format(subflow)
    )

plt.xlabel("Time (s)")
plt.ylabel("cwnd (packets)")
plt.title("LIA - Congestion Window of Subflows")
plt.grid(True, alpha=0.4)
plt.legend()
plt.tight_layout()
plt.savefig("lia_cwnd_clean.png", dpi=200)
plt.close()

print("Da tao: lia_cwnd_clean.png")


# ============================================================
# 2. Do thi zoom: gioi han truc Y de thay ro vung 0-25 packet
# ============================================================

plt.figure(figsize=(12, 5))

for subflow in sorted(data.keys()):
    plt.plot(
        data[subflow]["time"],
        data[subflow]["cwnd"],
        linewidth=1.4,
        label="Subflow {}".format(subflow)
    )

plt.xlabel("Time (s)")
plt.ylabel("cwnd (packets)")
plt.title("LIA - cwnd Zoom 0-25 packets")
plt.grid(True, alpha=0.4)
plt.ylim(0, 25)
plt.legend()
plt.tight_layout()
plt.savefig("lia_cwnd_zoom.png", dpi=200)
plt.close()

print("Da tao: lia_cwnd_zoom.png")


# ============================================================
# 3. Do thi event quan trong: chi danh dau fast recovery / loss
# ============================================================

important_events = {
    "three_dup_ack_reduce_ssthresh_plus_3mss": {
        "label": "3 dupACK: cwnd = ssthresh + 3MSS",
        "marker": "x",
        "size": 70
    },
    "dup_ack_fast_recovery_cwnd_plus_mss": {
        "label": "Fast recovery dupACK: cwnd += MSS",
        "marker": "^",
        "size": 45
    },
    "full_ack_exit_fast_recovery_cwnd_min": {
        "label": "Full ACK: cwnd = min(...)",
        "marker": "s",
        "size": 45
    }
}

plt.figure(figsize=(12, 5))

# Ve duong nen cwnd truoc
for subflow in sorted(data.keys()):
    plt.plot(
        data[subflow]["time"],
        data[subflow]["cwnd"],
        linewidth=1.0,
        alpha=0.7,
        label="Subflow {} cwnd".format(subflow)
    )

# Danh dau event quan trong
for event_name, info in important_events.items():
    for subflow in sorted(data.keys()):
        xs = []
        ys = []

        for t, c, e in zip(
            data[subflow]["time"],
            data[subflow]["cwnd"],
            data[subflow]["event"]
        ):
            if e == event_name:
                xs.append(t)
                ys.append(c)

        if xs:
            plt.scatter(
                xs,
                ys,
                marker=info["marker"],
                s=info["size"],
                label="{} - Subflow {}".format(info["label"], subflow)
            )

plt.xlabel("Time (s)")
plt.ylabel("cwnd (packets)")
plt.title("LIA - Important Fast Recovery Events")
plt.grid(True, alpha=0.4)
plt.ylim(0, 25)
plt.legend(fontsize=8)
plt.tight_layout()
plt.savefig("lia_cwnd_events_only.png", dpi=200)
plt.close()

print("Da tao: lia_cwnd_events_only.png")


# ============================================================
# 4. Do thi tach rieng tung subflow
# ============================================================

for subflow in sorted(data.keys()):
    plt.figure(figsize=(12, 4))

    plt.plot(
        data[subflow]["time"],
        data[subflow]["cwnd"],
        linewidth=1.4,
        label="Subflow {}".format(subflow)
    )

    for event_name, info in important_events.items():
        xs = []
        ys = []

        for t, c, e in zip(
            data[subflow]["time"],
            data[subflow]["cwnd"],
            data[subflow]["event"]
        ):
            if e == event_name:
                xs.append(t)
                ys.append(c)

        if xs:
            plt.scatter(
                xs,
                ys,
                marker=info["marker"],
                s=info["size"],
                label=info["label"]
            )

    plt.xlabel("Time (s)")
    plt.ylabel("cwnd (packets)")
    plt.title("LIA - cwnd and Events of Subflow {}".format(subflow))
    plt.grid(True, alpha=0.4)
    plt.ylim(0, 25)
    plt.legend(fontsize=8)
    plt.tight_layout()

    filename = "lia_cwnd_subflow_{}.png".format(subflow)
    plt.savefig(filename, dpi=200)
    plt.close()

    print("Da tao:", filename)