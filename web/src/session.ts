// React state around the engine. The "live" session backs the student portal and the
// registrar (one shared term you can act on); the "lab" replays a file frame by frame.
import { useCallback, useEffect, useMemo, useRef, useState } from 'react'
import { newEngine, playAll, type Engine, type Frame, type Header, type LogRec, type SkipRec } from './engine'
import { makeClock } from './i18n'

export interface Term {
  header: Header
  frame: Frame
  history: LogRec[]  // every record so far, each with its ts
  source: { name: string; text: string }
}

export interface ActionResult { ts: number; log: LogRec[]; skips: SkipRec[]; error?: string }

export function useClock(frame: Frame | undefined) {
  const sections = frame?.sections
  return useMemo(() => makeClock(sections ? sections.flatMap((s) => [s.start, s.end]) : []), [sections])
}

export function useLiveTerm(initial: { name: string; text: string }) {
  const engine = useRef<Engine | null>(null)
  const [term, setTerm] = useState<Term | null>(null)
  const [error, setError] = useState<string | null>(null)

  const load = useCallback(async (text: string, name: string) => {
    engine.current ??= await newEngine()
    try {
      const { header, frames } = playAll(engine.current, text, name)
      const history = frames.flatMap((f) => f.log.map((r) => ({ ...r, ts: f.ts })))
      setTerm({ header, frame: frames[frames.length - 1], history, source: { name, text } })
      setError(null)
      return true
    } catch (e) {
      setError((e as Error).message)
      return false
    }
  }, [])

  useEffect(() => {
    void load(initial.text, initial.name)
  }, [load, initial.text, initial.name])

  // Queue one event at the next timestep and process it (with any cascade).
  const act = useCallback((build: (ts: number) => string): ActionResult => {
    const e = engine.current
    if (!e) return { ts: 0, log: [], skips: [], error: 'engine not ready' }
    const ts = e.now() + 1
    try {
      e.submit(build(ts))
      const f = e.step()
      setTerm((t) => (t ? { ...t, frame: f, history: [...t.history, ...f.log.map((r) => ({ ...r, ts: f.ts }))] } : t))
      return { ts: f.ts, log: f.log, skips: f.skips }
    } catch (err) {
      return { ts, log: [], skips: [], error: (err as Error).message }
    }
  }, [])

  const explain = useCallback((sid: string, sec: string) => engine.current?.explain(sid, sec) ?? null, [])
  const output = useCallback(() => engine.current?.output() ?? '', [])

  return { term, error, load, act, explain, output }
}
export type LiveTerm = ReturnType<typeof useLiveTerm>

export function useLab() {
  const engine = useRef<Engine | null>(null)
  const [run, setRun] = useState<{ header: Header; frames: Frame[]; output: string; name: string } | null>(null)
  const [error, setError] = useState<string | null>(null)

  const load = useCallback(async (text: string, name: string) => {
    engine.current ??= await newEngine()
    try {
      const { header, frames } = playAll(engine.current, text, name)
      setRun({ header, frames, output: engine.current.output(), name })
      setError(null)
    } catch (e) {
      setError((e as Error).message)
    }
  }, [])

  return { run, error, load }
}
