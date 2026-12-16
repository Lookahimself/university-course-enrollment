// Shared pieces: icons, the four-gate check, the day line, section cards and chips.
import { motion } from 'motion/react'
import type { ReactNode, SVGProps } from 'react'
import type { Explain, Frame, Header, LogRec, SectionState, StudentInfo } from './engine'
import { useI18n, type Clock } from './i18n'

// ── icons: 20px grid, 1.6 stroke, round caps ──
type IP = SVGProps<SVGSVGElement> & { size?: number }
const svg = ({ size = 18, ...p }: IP) => ({
  width: size, height: size, viewBox: '0 0 20 20', fill: 'none', stroke: 'currentColor',
  strokeWidth: 1.6, strokeLinecap: 'round' as const, strokeLinejoin: 'round' as const, 'aria-hidden': true, ...p,
})
export const I = {
  student: (p: IP) => <svg {...svg(p)}><circle cx="10" cy="6.5" r="3" /><path d="M3.5 17c.8-3.3 3.4-5 6.5-5s5.7 1.7 6.5 5" /></svg>,
  registrar: (p: IP) => <svg {...svg(p)}><path d="M3 8l7-4.5L17 8M4.5 8v7M8.5 8v7M11.5 8v7M15.5 8v7M3 16.5h14" /></svg>,
  lab: (p: IP) => <svg {...svg(p)}><path d="M8 3h4M8.7 3v5L4 15.6A1 1 0 0 0 4.9 17h10.2a1 1 0 0 0 .9-1.4L11.3 8V3M6.4 12.5h7.2" /></svg>,
  guide: (p: IP) => <svg {...svg(p)}><path d="M10 5.5C8.5 4.3 6.4 4 3.5 4v11c2.9 0 5 .3 6.5 1.5 1.5-1.2 3.6-1.5 6.5-1.5V4c-2.9 0-5 .3-6.5 1.5zM10 5.5v11" /></svg>,
  sun: (p: IP) => <svg {...svg(p)}><circle cx="10" cy="10" r="3.2" /><path d="M10 2.5v1.8M10 15.7v1.8M2.5 10h1.8M15.7 10h1.8M4.7 4.7l1.3 1.3M14 14l1.3 1.3M4.7 15.3L6 14M14 6l1.3-1.3" /></svg>,
  moon: (p: IP) => <svg {...svg(p)}><path d="M16 12.3A6.5 6.5 0 0 1 7.7 4a6.5 6.5 0 1 0 8.3 8.3z" /></svg>,
  play: (p: IP) => <svg {...svg(p)}><path d="M6.5 4.5v11l9-5.5z" fill="currentColor" /></svg>,
  pause: (p: IP) => <svg {...svg(p)}><path d="M7 4.5v11M13 4.5v11" strokeWidth={2.4} /></svg>,
  next: (p: IP) => <svg {...svg(p)}><path d="M5 4.5l7 5.5-7 5.5zM15 4.5v11" /></svg>,
  prev: (p: IP) => <svg {...svg(p)}><path d="M15 4.5L8 10l7 5.5zM5 4.5v11" /></svg>,
  first: (p: IP) => <svg {...svg(p)}><path d="M16 5l-5 5 5 5M10 5l-5 5 5 5" /></svg>,
  last: (p: IP) => <svg {...svg(p)}><path d="M4 5l5 5-5 5M10 5l5 5-5 5" /></svg>,
  check: (p: IP) => <svg {...svg(p)}><path d="M4.5 10.5l3.5 3.5 7.5-8" /></svg>,
  cross: (p: IP) => <svg {...svg(p)}><path d="M5.5 5.5l9 9M14.5 5.5l-9 9" /></svg>,
  queue: (p: IP) => <svg {...svg(p)}><path d="M4 6h12M4 10h9M4 14h6" /></svg>,
  swap: (p: IP) => <svg {...svg(p)}><path d="M4 7h11l-3-3M16 13H5l3 3" /></svg>,
  up: (p: IP) => <svg {...svg(p)}><path d="M10 16V5M5.5 9.5L10 5l4.5 4.5" /></svg>,
  minus: (p: IP) => <svg {...svg(p)}><path d="M5 10h10" /></svg>,
  plus: (p: IP) => <svg {...svg(p)}><path d="M10 5v10M5 10h10" /></svg>,
  lock: (p: IP) => <svg {...svg(p)}><rect x="4.5" y="9" width="11" height="8" rx="1.5" /><path d="M7 9V6.5a3 3 0 0 1 6 0V9" /></svg>,
  download: (p: IP) => <svg {...svg(p)}><path d="M10 3.5v9M6 8.5l4 4 4-4M4 16.5h12" /></svg>,
  upload: (p: IP) => <svg {...svg(p)}><path d="M10 12.5v-9M6 7.5l4-4 4 4M4 16.5h12" /></svg>,
  reset: (p: IP) => <svg {...svg(p)}><path d="M3.5 10a6.5 6.5 0 1 0 2-4.7M3.5 3.5v3.5H7" /></svg>,
  skip: (p: IP) => <svg {...svg(p)}><path d="M4 13c1.5-4 5-6 9-5.2M13 5l1.5 3-3 1.2" /></svg>,
  globe: (p: IP) => <svg {...svg(p)}><circle cx="10" cy="10" r="7" /><path d="M3 10h14M10 3c2 2 3 4.3 3 7s-1 5-3 7c-2-2-3-4.3-3-7s1-5 3-7z" /></svg>,
}

// ── small atoms ──
export function Initials({ sid, tone = 'neutral' }: { sid: string; tone?: 'neutral' | 'ok' | 'wait' | 'bad' | 'me' }) {
  const { student } = useI18n()
  const name = student(sid)
  const letters = name === sid ? sid.slice(-2) : name.split(' ').map((w) => w[0]).join('').slice(0, 2)
  return <span className={`initials ${tone}`} aria-hidden="true">{letters}</span>
}

export function Badge({ kind, children }: { kind: 'ok' | 'wait' | 'bad' | 'info' | 'muted'; children: ReactNode }) {
  return <span className={`badge ${kind}`}>{children}</span>
}

export function resultKind(r: LogRec): 'ok' | 'wait' | 'bad' | 'info' {
  if (r.result === 'Waitlisted') return 'wait'
  if (r.result === 'Rejected') return 'bad'
  if (r.action === 'Promote') return 'info'
  return 'ok'
}

// ── the four gates ──
type GateState = 'pass' | 'fail' | 'skip' | 'queue'
export interface GateRow { key: 'gPrereq' | 'gTime' | 'gCredits' | 'gSeats'; state: GateState; detail: string }

export function evaluateGates(
  ex: Explain, sec: SectionState, me: StudentInfo, frame: Frame, header: Header, clock: Clock,
  i18n: ReturnType<typeof useI18n>,
): { pre: string | null; rows: GateRow[]; verdict: 'ok' | 'wait' | 'bad'; failed?: GateRow['key'] } {
  const { course, lang } = i18n
  const ar = lang === 'ar'
  let pre: string | null = null
  if (!ex.active) pre = ar ? 'الشعبة مغلقة، فلا يُفحص الطلب.' : 'The section is closed, so the request is not checked.'
  else if (ex.enrolled) pre = ar ? 'أنت مسجّل في هذه الشعبة.' : 'You are enrolled in this section.'
  else if (ex.waiting) pre = ar ? 'أنت في طابور هذه الشعبة.' : 'You are on this waitlist.'
  else if (ex.sameCourse) pre = ar ? `أنت مسجّل في ${ex.sameCourse} من نفس المقرر، فالمتاح هو التبديل.` : `You hold ${ex.sameCourse} of the same course, so this is a swap.`
  const cinfo = header.courses.find((c) => c.cid === sec.cid)
  const clashSec = ex.clash ? frame.sections.find((s) => s.id === ex.clash) : undefined
  const rows: GateRow[] = []
  const prereqOk = ex.missing.length === 0
  rows.push({
    key: 'gPrereq', state: prereqOk ? 'pass' : 'fail',
    detail: prereqOk
      ? (cinfo?.prereqs.length ? (ar ? `أنجزت ${cinfo.prereqs.map(course).join('، ')}` : `Completed ${cinfo.prereqs.map(course).join(', ')}`) : (ar ? 'المقرر بلا متطلب' : 'No prerequisite'))
      : (ar ? `ينقصك ${ex.missing.map(course).join('، ')}` : `Missing ${ex.missing.map(course).join(', ')}`),
  })
  const timeOk = !ex.clash
  rows.push({
    key: 'gTime', state: !prereqOk ? 'skip' : timeOk ? 'pass' : 'fail',
    detail: timeOk
      ? (ar ? `${clock.range(sec.start, sec.end)} لا يتعارض مع جدولك` : `${clock.range(sec.start, sec.end)} fits your timetable`)
      : (ar ? `يتعارض مع ${course(clashSec?.cid ?? '')} (${ex.clash}) ${clashSec ? `${clock.range(clashSec.start, clashSec.end)}` : ''}` : `Clashes with ${course(clashSec?.cid ?? '')} (${ex.clash}) ${clashSec ? `${clock.range(clashSec.start, clashSec.end)}` : ''}`),
  })
  const total = ex.credits.have + ex.credits.add
  const creditsOk = total <= ex.credits.max
  rows.push({
    key: 'gCredits', state: !prereqOk || !timeOk ? 'skip' : creditsOk ? 'pass' : 'fail',
    detail: `\u2066${ex.credits.have} + ${ex.credits.add} = ${total} ${creditsOk ? '≤' : '>'} ${ex.credits.max}\u2069`,
  })
  const reached = prereqOk && timeOk && creditsOk
  const free = ex.seats.free > 0
  // Predicted place: everyone already waiting with a level >= mine is ahead (they asked earlier).
  const rank = (l: string) => ['Freshman', 'Sophomore', 'Junior', 'Senior'].indexOf(l)
  const ahead = sec.waitlist.filter((sid) => rank(header.students.find((s) => s.sid === sid)?.level ?? '') >= rank(me.level)).length
  rows.push({
    key: 'gSeats', state: !reached ? 'skip' : free ? 'pass' : 'queue',
    detail: free
      ? (ar ? `${ex.seats.free} من ${ex.seats.capacity} متاحة` : `${ex.seats.free} of ${ex.seats.capacity} free`)
      : (ar ? `ممتلئة، ترتيبك المتوقع في الطابور ${ahead + 1}` : `Full, your expected place in the queue is ${ahead + 1}`),
  })
  const failed = rows.find((r) => r.state === 'fail')?.key
  return { pre, rows, verdict: failed ? 'bad' : free ? 'ok' : 'wait', failed }
}

export function Gates({ rows, pre }: { rows: GateRow[]; pre: string | null }) {
  const { t } = useI18n()
  return (
    <ol className={`gates ${pre ? 'dimmed' : ''}`}>
      {rows.map((g, i) => (
        <motion.li
          key={g.key}
          className={`gate ${pre ? 'skip' : g.state}`}
          initial={{ opacity: 0, y: 6 }}
          animate={{ opacity: 1, y: 0 }}
          transition={{ delay: i * 0.06, duration: 0.22, ease: 'easeOut' }}
        >
          <span className="gate-mark">
            {pre || g.state === 'skip' ? i + 1 : g.state === 'pass' ? <I.check size={16} /> : g.state === 'fail' ? <I.cross size={16} /> : <I.queue size={16} />}
          </span>
          <span className="gate-text">
            <b>{t(g.key)}</b>
            <small>{pre || g.state === 'skip' ? t('notReached') : g.detail}</small>
          </span>
          <span className="gate-state">{pre || g.state === 'skip' ? '' : g.state === 'pass' ? t('pass') : g.state === 'fail' ? t('fail') : t('queueGate')}</span>
        </motion.li>
      ))}
    </ol>
  )
}

// ── day line: sections laid out on the time axis ──
export interface DayBlock { id: string; title: string; sub: string; start: number; end: number; tone: 'held' | 'wait' | 'ghost' | 'clash' }

export function DayLine({ blocks, range, clock }: { blocks: DayBlock[]; range: [number, number]; clock: Clock }) {
  const [lo, hi] = range
  const span = Math.max(1, hi - lo)
  const pos = (v: number) => ((clock.minutes(v) - lo) / span) * 100
  const ticks: number[] = []
  if (clock.hhmm) for (let m = Math.ceil(lo / 60) * 60; m <= hi; m += 60) ticks.push(m)
  else for (let v = lo; v <= hi; v += Math.max(1, Math.round(span / 8))) ticks.push(v)
  // Rows so overlapping blocks never sit on top of each other.
  const rows: DayBlock[][] = []
  for (const b of [...blocks].sort((x, y) => x.start - y.start)) {
    const row = rows.find((r) => r.every((o) => o.end <= b.start || b.end <= o.start))
    if (row) row.push(b)
    else rows.push([b])
  }
  return (
    <div className="dayline">
      <div className="day-track" style={{ height: Math.max(1, rows.length) * 64 + 12 }}>
        {ticks.map((m) => (
          <span key={m} className="day-grid" style={{ insetInlineStart: `${((m - lo) / span) * 100}%` }} />
        ))}
        {rows.flatMap((row, r) =>
            row.map((b) => (
              <motion.div
                key={b.id + b.tone}
                className={`day-block ${b.tone}`}
                style={{ insetInlineStart: `${pos(b.start)}%`, width: `${pos(b.end) - pos(b.start)}%`, top: 6 + r * 64 }}
                initial={{ opacity: 0, scale: 0.96 }}
                animate={{ opacity: 1, scale: 1 }}
                transition={{ duration: 0.2 }}
                title={`${b.title} · ${b.sub}`}
              >
                <b>{b.title}</b>
                <span className="num">{b.sub}</span>
              </motion.div>
            )),
          )}
      </div>
      <div className="day-hours num" aria-hidden="true">
        {ticks.map((m) => (
          <span key={m} style={{ insetInlineStart: `${((m - lo) / span) * 100}%` }}>
            {clock.hhmm ? `${Math.floor(m / 60)}:00` : m}
          </span>
        ))}
      </div>
    </div>
  )
}

export function timeRange(frame: Frame, clock: Clock): [number, number] {
  const mins = frame.sections.flatMap((s) => [clock.minutes(s.start), clock.minutes(s.end)])
  if (!mins.length) return [0, 1]
  const lo = Math.min(...mins), hi = Math.max(...mins)
  return clock.hhmm ? [Math.floor(lo / 60) * 60, Math.ceil(hi / 60) * 60] : [lo, hi]
}

// ── section card: seats as cells, waitlist as an ordered line ──
export function SectionCard({
  sec, clock, highlight, flash, children,
}: { sec: SectionState; clock: Clock; highlight?: string | null; flash?: Set<string>; children?: ReactNode }) {
  const { t, course, student } = useI18n()
  const empty = Math.max(0, sec.capacity - sec.roster.length)
  const tone = !sec.active ? 'closed' : sec.roster.length >= sec.capacity ? 'full' : 'open'
  return (
    <article className={`sec-card ${tone}`}>
      <header>
        <div>
          <h3>{course(sec.cid)}</h3>
          <span className="num muted">{sec.id} · {clock.range(sec.start, sec.end)}</span>
        </div>
        <span className="sec-count num">
          {sec.active ? <>{sec.roster.length}<small>/{sec.capacity}</small></> : <Badge kind="muted"><I.lock size={13} /> {t('closed')}</Badge>}
        </span>
      </header>
      <div className="seats" aria-label={`${sec.roster.length} / ${sec.capacity} ${t('seats')}`}>
        {sec.roster.map((sid) => (
          <motion.span
            layout
            layoutId={`${sid}|${sec.id}`}
            key={sid}
            className={`chip ${highlight === sid ? 'me' : ''} ${flash?.has(sid) ? 'flash' : ''}`}
            title={student(sid)}
            transition={{ type: 'spring', stiffness: 420, damping: 34 }}
          >
            <Initials sid={sid} tone={highlight === sid ? 'me' : 'ok'} /> <span className="num">{sid}</span>
          </motion.span>
        ))}
        {sec.active && Array.from({ length: empty }, (_, i) => <span key={`e${i}`} className="seat-empty" />)}
      </div>
      <div className="sec-queue">
        <span className="muted small">{t('queue')}</span>
        {sec.waitlist.length === 0 && <span className="muted small">{t('empty')}</span>}
        <ol>
          {sec.waitlist.map((sid, i) => (
            <motion.li
              layout
              layoutId={`${sid}|${sec.id}`}
              key={sid}
              className={`chip wait ${highlight === sid ? 'me' : ''}`}
              title={student(sid)}
              transition={{ type: 'spring', stiffness: 420, damping: 34 }}
            >
              <span className="qpos num">{i + 1}</span> <span className="num">{sid}</span>
            </motion.li>
          ))}
        </ol>
      </div>
      {children}
    </article>
  )
}

export function Segmented<T extends string>({ value, options, onChange, label }: { value: T; options: { v: T; label: ReactNode }[]; onChange: (v: T) => void; label: string }) {
  return (
    <div className="segmented" role="radiogroup" aria-label={label}>
      {options.map((o) => (
        <button key={o.v} role="radio" aria-checked={value === o.v} className={value === o.v ? 'on' : ''} onClick={() => onChange(o.v)}>
          {o.label}
        </button>
      ))}
    </div>
  )
}

export function download(name: string, text: string) {
  const url = URL.createObjectURL(new Blob([text], { type: 'text/plain' }))
  const a = document.createElement('a')
  a.href = url
  a.download = name
  a.click()
  URL.revokeObjectURL(url)
}
