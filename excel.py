import os
import pandas as pd

INPUT_CSV = "lia_cwnd_events.csv"
OUTPUT_EXCEL = "lia_cwnd_analysis.xlsx"

if not os.path.exists(INPUT_CSV):
    raise FileNotFoundError(
        "Khong tim thay file {}. Hay dat file nay cung thu muc voi script.".format(INPUT_CSV)
    )

# Doc CSV
df = pd.read_csv(INPUT_CSV)

# Chuyen cac cot so ve kieu numeric neu co
numeric_cols = [
    "time",
    "subflow",
    "oldCwndBytes",
    "newCwndBytes",
    "oldCwndPackets",
    "newCwndPackets",
    "ssthreshBytes",
    "ssthreshPackets",
    "bytesInFlightBytes",
    "bytesInFlightPackets",
    "totalCwndBytes",
    "totalCwndPackets",
    "alpha",
    "rtt"
]

for col in numeric_cols:
    if col in df.columns:
        df[col] = pd.to_numeric(df[col], errors="coerce")

# Sap xep theo subflow va thoi gian
df = df.sort_values(by=["subflow", "time"]).reset_index(drop=True)

# Them cot phan tich
if "newCwndPackets" in df.columns and "oldCwndPackets" in df.columns:
    df["deltaCwndPackets_in_event"] = df["newCwndPackets"] - df["oldCwndPackets"]

if "newCwndBytes" in df.columns and "oldCwndBytes" in df.columns:
    df["deltaCwndBytes_in_event"] = df["newCwndBytes"] - df["oldCwndBytes"]

# So sanh cwnd hien tai voi cwnd truoc do cua cung subflow
if "newCwndPackets" in df.columns:
    df["previousNewCwndPackets"] = df.groupby("subflow")["newCwndPackets"].shift(1)
    df["deltaFromPreviousPackets"] = df["newCwndPackets"] - df["previousNewCwndPackets"]
    df["isCwndDecrease"] = df["deltaFromPreviousPackets"] < 0

# Tach rieng subflow
df_sf0 = df[df["subflow"] == 0].copy()
df_sf1 = df[df["subflow"] == 1].copy()

# Cac lan cwnd giam
if "isCwndDecrease" in df.columns:
    df_decrease = df[df["isCwndDecrease"] == True].copy()
else:
    df_decrease = pd.DataFrame()

# Thong ke theo subflow
summary_items = []

for sf, group in df.groupby("subflow"):
    item = {
        "subflow": sf,
        "num_records": len(group)
    }

    if "newCwndPackets" in group.columns:
        item["min_cwnd_packets"] = group["newCwndPackets"].min()
        item["max_cwnd_packets"] = group["newCwndPackets"].max()
        item["mean_cwnd_packets"] = group["newCwndPackets"].mean()
        item["final_cwnd_packets"] = group["newCwndPackets"].iloc[-1]

    if "rtt" in group.columns:
        item["min_rtt_s"] = group["rtt"].min()
        item["max_rtt_s"] = group["rtt"].max()
        item["mean_rtt_s"] = group["rtt"].mean()

    if "alpha" in group.columns:
        item["min_alpha"] = group["alpha"].min()
        item["max_alpha"] = group["alpha"].max()
        item["mean_alpha"] = group["alpha"].mean()

    if "isCwndDecrease" in group.columns:
        item["num_cwnd_decrease"] = int(group["isCwndDecrease"].sum())

    summary_items.append(item)

df_summary = pd.DataFrame(summary_items)

# Dem so lan moi event xuat hien
if "event" in df.columns:
    df_event_counts = (
        df.groupby(["subflow", "event"])
        .size()
        .reset_index(name="count")
        .sort_values(by=["subflow", "count"], ascending=[True, False])
    )
else:
    df_event_counts = pd.DataFrame()

# Ghi ra Excel
with pd.ExcelWriter(OUTPUT_EXCEL, engine="openpyxl") as writer:
    df.to_excel(writer, sheet_name="Raw_Data", index=False)
    df_sf0.to_excel(writer, sheet_name="Subflow_0", index=False)
    df_sf1.to_excel(writer, sheet_name="Subflow_1", index=False)
    df_summary.to_excel(writer, sheet_name="Summary_By_Subflow", index=False)

    if not df_decrease.empty:
        df_decrease.to_excel(writer, sheet_name="Cwnd_Decrease_Events", index=False)

    if not df_event_counts.empty:
        df_event_counts.to_excel(writer, sheet_name="Event_Counts", index=False)

print("Da tao file Excel:", OUTPUT_EXCEL)