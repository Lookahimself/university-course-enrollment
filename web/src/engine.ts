// Thin typed wrapper over the C++ engine compiled to WebAssembly (engine/wasm/wasm_api.cpp).
// Every decision the portal shows comes from this module: there is no JavaScript copy
// of the enrollment rules.

export type Level = 'Senior' | 'Junior' | 'Sophomore' | 'Freshman'

export interface CourseInfo { cid: string; credits: number; prereqs: string[] }
export interface StudentInfo { sid: string; level: Level; gpa: number; maxCredits: number; completed: string[] }
export interface Header {
  meta: { input: string; totalEvents: number; lastTs: number; warnings: string[]; defaultCredits: number }
  courses: CourseInfo[]
  students: StudentInfo[]
}
export interface LogRec { action: string; sid: string; sec: string; result: string; reason: string; waited?: number; text: string; ts?: number }
export interface SkipRec { sid: string; sec: string; reason: string }
export interface SectionState { id: string; cid: string; capacity: number; start: number; end: number; active: boolean; roster: string[]; waitlist: string[] }
export interface StudentState { sid: string; credits: number; sections: string[]; waiting: string[] }
interface Count { requests: number; ok: number; rejected: number }
export interface Stats {
  enroll: Count & { waitlisted: number }
  swap: Count
  drop: Count
  sectionsOpened: number; sectionsClosed: number; closeDrops: number
  promotions: number; latencySum: number; latencyMax: number
  conflicts: { time: number; prereq: number; credits: number }
  otherRejections: { duplicate: number; closed: number; full: number; unknown: number; other: number }
  skips: { time: number; credits: number; prereq: number }
  byLevel: Record<Level, { requests: number; ok: number; waitlisted: number; rejected: number; promoted: number }>
}
export interface Frame {
  ts: number; events: string[]; log: LogRec[]; skips: SkipRec[]
  sections: SectionState[]; students: StudentState[]; stats: Stats
}
export interface Explain {
  active: boolean; enrolled: boolean; waiting: boolean; sameCourse: string | null
  missing: string[]; clash: string | null
  credits: { have: number; add: number; max: number }
  seats: { free: number; capacity: number; queue: number }
}

type Module = { ccall: (name: string, ret: string | null, types: string[], args: unknown[]) => unknown }

export class Engine {
  readonly #m: Module
  constructor(m: Module) { this.#m = m }

  #str(fn: string, ...args: string[]): string {
    return this.#m.ccall(fn, 'string', args.map(() => 'string'), args) as string
  }
  #json<T>(fn: string, ...args: string[]): T {
    const v = JSON.parse(this.#str(fn, ...args)) as T & { error?: string }
    if (v && typeof v === 'object' && 'error' in v && v.error) throw new Error(v.error)
    return v
  }

  load(text: string, name: string): void { this.#json('sim_load', text, name) }
  header(): Header { return this.#json('sim_header') }
  frame(): Frame { return this.#json('sim_frame') }
  step(): Frame { return this.#json('sim_step') }
  hasNext(): boolean { return this.#m.ccall('sim_has_next', 'number', [], []) === 1 }
  now(): number { return this.#m.ccall('sim_now', 'number', [], []) as number }
  submit(line: string): void { this.#json('sim_submit', line) }
  explain(sid: string, sec: string): Explain { return this.#json('sim_explain', sid, sec) }
  output(): string { return this.#str('sim_output') }
}

// Each call gets its own module instance (own memory), so the portal and the lab
// can run two independent simulations side by side.
export async function newEngine(): Promise<Engine> {
  // Loaded on demand: the module carries the WebAssembly binary inline (~380 KB).
  const { default: createEngine } = await import('./engine/enroll.mjs')
  return new Engine((await createEngine()) as Module)
}

/** Loads a file and plays every scripted event; returns all frames (frame 0 = before TS 1). */
export function playAll(engine: Engine, text: string, name: string): { header: Header; frames: Frame[] } {
  engine.load(text, name)
  const frames = [engine.frame()]
  while (engine.hasNext()) frames.push(engine.step())
  return { header: engine.header(), frames }
}
