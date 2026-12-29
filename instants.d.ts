// Generated from the ZX01 image descriptor table.
export interface ZoneRules {
  before: ZoneOffset;
  at: number[];
  trans: ZoneOffset[];
}

export interface ZoneOffset {
  offset: number;
  dst: number;
  name: string;
}

export declare function civilFields(arg0: number): [number, number, number, number];

export declare function civilDays(arg0: number, arg1: number, arg2: number): number;

export declare function zoneAt(arg0: ZoneRules, arg1: number): ZoneOffset;

export declare function parseZone(arg0: string | number[] | Uint8Array): ZoneRules;

export declare function readZone(arg0: string): string | null;
