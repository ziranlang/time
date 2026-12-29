import { print } from "ziran";
import * as instants from "../instants.c";

export function main(): void {
  const data = instants.readZone("America/New_York");
  if (data === null || instants.readZone("Missing/Zone") !== null) {
    throw Error("timezone lookup");
  }
  const z = instants.parseZone(data);
  const jan = instants.zoneAt(z, 1704067200);
  const july = instants.zoneAt(z, 1719792000);
  if (jan.offset !== -18000 || july.offset !== -14400 || jan.name !== "EST") {
    throw Error("timezone transition");
  }
  const date = instants.civilFields(-1);
  if (
    date[0] !== 1969 ||
    date[1] !== 12 ||
    date[2] !== 31 ||
    instants.civilDays(1969, 13, 1) !== 0
  ) {
    throw Error("epoch normalization");
  }
  print("PASS:time/instants");
}
