/***** CONFIGURATION *****/
const CHANNEL_ID = "3220815";
const READ_API_KEY = "NI1QL5WOP9CF3U3G";
const TOTAL_SLOTS = 4;

/***** ThingSpeak URL *****/
const url = `https://api.thingspeak.com/channels/${CHANNEL_ID}/feeds/last.json?api_key=${READ_API_KEY}`;

async function updateData() {
  try {
    const response = await fetch(url);
    const data = await response.json();

    // Slot-wise data (0 = Free, 1 = Occupied)
    const slots = [
      Number(data.field1) || 0,
      Number(data.field2) || 0,
      Number(data.field3) || 0,
      Number(data.field4) || 0
    ];

    // Gate status
    const gateOpen = Number(data.field5) === 1;

    const occupied = slots.filter(v => v === 1).length;
    const available = TOTAL_SLOTS - occupied;

    document.getElementById("available").innerText = available;
    document.getElementById("occupied").innerText = occupied;

    const gate = document.getElementById("gate");
    gate.innerText = gateOpen ? "Open" : "Closed";
    gate.className = gateOpen
      ? "text-4xl font-bold text-lime-400 glow-lime"
      : "text-4xl font-bold text-red-400 glow-red";

    const slotsDiv = document.getElementById("slots");
    slotsDiv.innerHTML = "";

    slots.forEach((val, i) => {
      slotsDiv.innerHTML += `
        <div class="p-4 rounded-xl border-2 ${
          val ? "bg-red-900 border-glow-red" : "bg-green-900 border-glow-green"
        } text-center">
          <div class="text-xl font-bold">Slot ${i + 1}</div>
          <div class="text-sm ${
            val ? "text-red-200" : "text-green-200"
          }">
            ${val ? "Occupied" : "Available"}
          </div>
        </div>
      `;
    });

  } catch (error) {
    console.error("ThingSpeak Fetch Error:", error);
  }
}

setInterval(updateData, 5000);
window.onload = updateData;
