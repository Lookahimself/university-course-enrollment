// Student portal: one student's term. Every button sends a real event (E, D or S)
// to the engine at the next timestep; the side panel shows the engine's four checks.
import { motion } from 'motion/react'
import { Fragment, useMemo, useState } from 'react'
import type { LogRec, SectionState } from '../engine'
import { useI18n } from '../i18n'
import { PersonaPicker } from '../PersonaPicker'
import type { ActionResult, LiveTerm } from '../session'
import { useClock } from '../session'
import { Badge, DayLine, Gates, I, Initials, evaluateGates, resultKind, timeRange, type DayBlock } from '../ui'

export function Portal({ live, persona, setPersona }: { live: LiveTerm; persona: string; setPersona: (s: string) => void }) {
  const i18n = useI18n()
  const { t, course, student, level, narrate, lang } = i18n
  const term = live.term!
  const { header, frame } = term
  const clock = useClock(frame)
  const [picked, setPicked] = useState<string | null>(() => new URLSearchParams(location.search).get('pick')) // ?pick=SEC preselects a section
  const [last, setLast] = useState<(ActionResult & { sid: string }) | null>(null)

  const me = header.students.find((s) => s.sid === persona) ?? header.students[0]
  const state = frame.students.find((s) => s.sid === me.sid)!
  const secById = useMemo(() => new Map(frame.sections.map((s) => [s.id, s])), [frame])
  const pickedSec = picked ? secById.get(picked) : undefined
  const ex = pickedSec ? live.explain(me.sid, pickedSec.id) : null
  const check = ex && pickedSec ? evaluateGates(ex, pickedSec, me, frame, header, clock, i18n) : null
  // What last happened to this student: their own request, or a promotion/closure that moved them.
  const mine = term.history.filter((r) => r.sid === me.sid)
  const recentTs = mine.length ? mine[mine.length - 1].ts ?? 0 : 0
  const recent = mine.filter((r) => r.ts === recentTs)
  const myError = last && last.sid === me.sid && last.error ? last.error : null

  const blocks: DayBlock[] = [
    ...state.sections.map((id) => {
      const s = secById.get(id)!
      return { id, title: course(s.cid), sub: `${clock.range(s.start, s.end)} · ${id}`, start: s.start, end: s.end, tone: (check?.failed === 'gTime' && ex?.clash === id ? 'clash' : 'held') as DayBlock['tone'] }
    }),
    ...(pickedSec && !state.sections.includes(pickedSec.id)
      ? [{ id: pickedSec.id, title: course(pickedSec.cid), sub: `${clock.range(pickedSec.start, pickedSec.end)} · ${pickedSec.id}`, start: pickedSec.start, end: pickedSec.end, tone: 'ghost' as const }]
      : []),
  ]

  const run = (build: (ts: number) => string) => {
    const r = live.act(build)
    setLast({ ...r, sid: me.sid })
  }
  const actionFor = (sec: SectionState) => {
    const e = live.explain(me.sid, sec.id)
    if (!e) return null
    if (e.enrolled) return { label: t('drop'), kind: 'quiet', go: () => run((ts) => `D ${ts} ${me.sid} ${sec.id}`) }
    if (e.waiting) return { label: t('leaveQueue'), kind: 'quiet', go: () => run((ts) => `D ${ts} ${me.sid} ${sec.id}`) }
    if (!e.active) return { label: t('closed'), kind: 'disabled', go: () => {} }
    if (e.sameCourse) {
      const from = e.sameCourse
      return { label: t('swapHere'), kind: 'primary', go: () => run((ts) => `S ${ts} ${me.sid} ${from} ${sec.id}`) }
    }
    return { label: e.seats.free > 0 ? t('register') : t('joinQueue'), kind: 'primary', go: () => run((ts) => `E ${ts} ${me.sid} ${sec.id}`) }
  }

  const completed = me.completed
  const courses = header.courses.filter((c) => frame.sections.some((s) => s.cid === c.cid))

  return (
    <>
      <section className="band">
        <div className="band-inner">
          <div>
            <h1>{t('hello')} {student(me.sid).split(' ')[0]}</h1>
            <p>
              {level(me.level)} · <bdi className="num">{me.sid}</bdi> · {t('gpa')} <span className="num">{me.gpa.toFixed(2)}</span>
            </p>
          </div>
          <PersonaPicker students={header.students} value={me.sid} onChange={(sid) => { setPersona(sid); setPicked(null) }} />
        </div>
      </section>

      <div className="page portal">
        <div className="main-col">
          <div className="facts">
            <div className="fact">
              <span>{t('credits')}</span>
              <b className="num"><span dir="ltr">{state.credits}<small> / {me.maxCredits}</small></span></b>
              <i className="meter"><i style={{ inlineSize: `${Math.min(100, (state.credits / me.maxCredits) * 100)}%` }} /></i>
            </div>
            <div className="fact"><span>{t('enrolledCount')}</span><b className="num">{state.sections.length}</b></div>
            <div className="fact"><span>{t('waitingCount')}</span><b className="num">{state.waiting.length}</b></div>
            <div className="fact"><span>{t('completedCount')}</span><b className="num">{completed.length}</b></div>
          </div>

          <section className="panel">
            <header className="panel-head">
              <h2>{t('myDay')}</h2>
              <small className="muted">{t('myDayNote')}</small>
            </header>
            <DayLine blocks={blocks} range={timeRange(frame, clock)} clock={clock} />
          </section>

          <section className="catalog" aria-label={t('catalog')}>
            <header className="panel-head bare">
              <h2>{t('catalog')}</h2>
              <small className="muted">{t('catalogNote')}</small>
            </header>
            {courses.map((c) => (
              <div key={c.cid} className="course-row">
                <div className="course-id">
                  <h3>{course(c.cid)}</h3>
                  <span className="num muted small">{c.cid} · {c.credits} {t('hours')}</span>
                  <div className="prereqs">
                    {c.prereqs.length === 0 && <span className="pill">{t('noPrereq')}</span>}
                    {c.prereqs.map((p) => (
                      <span key={p} className={`pill ${completed.includes(p) ? 'ok' : 'bad'}`}>
                        {completed.includes(p) ? <I.check size={12} /> : <I.cross size={12} />} {course(p)}
                      </span>
                    ))}
                  </div>
                </div>
                <div className="course-secs">
                  {frame.sections.filter((s) => s.cid === c.cid).map((s) => {
                    const a = actionFor(s)
                    const mine = state.sections.includes(s.id)
                    const waiting = state.waiting.includes(s.id)
                    const full = s.roster.length >= s.capacity
                    return (
                      <Fragment key={s.id}>
                      <div
                        className={`sec-row ${picked === s.id ? 'picked' : ''} ${!s.active ? 'closed' : ''}`}
                        onClick={() => setPicked(s.id)}
                        onKeyDown={(e) => { if (e.key === 'Enter') setPicked(s.id) }}
                        tabIndex={0}
                        role="button"
                        aria-pressed={picked === s.id}
                      >
                        <span className="sec-id num">{s.id}</span>
                        <span className="num nowrap">{clock.range(s.start, s.end)}</span>
                        <span className="sec-fill">
                          <span className="num small">{s.roster.length}/{s.capacity}{s.waitlist.length ? ` · ${t('queue')} ${s.waitlist.length}` : ''}</span>
                          <i className={`meter ${full ? 'full' : ''}`}><i style={{ inlineSize: `${s.capacity ? (s.roster.length / s.capacity) * 100 : 0}%` }} /></i>
                        </span>
                        <span className="sec-status">
                          {mine && <Badge kind="ok">{t('enrolled')}</Badge>}
                          {waiting && <Badge kind="wait">{t('waiting')} {s.waitlist.indexOf(me.sid) + 1}</Badge>}
                        </span>
                        {a && (
                          <button
                            className={`btn ${a.kind}`}
                            disabled={a.kind === 'disabled'}
                            onClick={(e) => { e.stopPropagation(); setPicked(s.id); a.go() }}
                          >
                            {a.label}
                          </button>
                        )}
                      </div>
                      {picked === s.id && recent.length > 0 && recent.some((r) => r.sec.includes(s.id)) && (
                        <p className="row-result" aria-live="polite">{recent.filter((r) => r.sec.includes(s.id)).map(narrate).join(' · ')}</p>
                      )}
                      </Fragment>
                    )
                  })}
                </div>
              </div>
            ))}
          </section>
        </div>

        <aside className="side-col">
          <section className="panel sticky">
            <header className="panel-head">
              <h2>{t('checks')}</h2>
              {pickedSec && <small className="num muted">{pickedSec.id}</small>}
            </header>
            {!check && <p className="muted lead">{t('pickSection')}</p>}
            {check && pickedSec && (
              <>
                <p className="lead">
                  {lang === 'ar' ? <>طلب <b>{course(pickedSec.cid)}</b> (<bdi className="num">{pickedSec.id}</bdi>). {t('checksIntro')}</>
                    : <>A request for <b>{course(pickedSec.cid)}</b> (<bdi className="num">{pickedSec.id}</bdi>). {t('checksIntro')}</>}
                </p>
                {check.pre && <p className="pre-note">{check.pre}</p>}
                <Gates key={`${pickedSec.id}-${me.sid}-${frame.ts}`} rows={check.rows} pre={check.pre} />
              </>
            )}

            {(recent.length > 0 || myError) && (
              <motion.div key={`${me.sid}-${recentTs}`} className="verdict" initial={{ opacity: 0, y: 8 }} animate={{ opacity: 1, y: 0 }} transition={{ duration: 0.22, ease: 'easeOut' }}>
                <span className="verdict-label">{t('lastResult')} · {t('step')} <span className="num">{recentTs}</span></span>
                {myError && <p>{myError}</p>}
                {recent.map((r: LogRec, i) => (
                  <p key={i} className={`v-line ${resultKind(r)}`}>{narrate(r)}</p>
                ))}
                {recent[0] && <code className="raw num">{recent.map((r) => r.text).join('\n')}</code>}
              </motion.div>
            )}
          </section>

          {state.waiting.length > 0 && (
            <section className="panel">
              <header className="panel-head"><h2>{t('queue')}</h2><small className="muted">{t('priorityRule')}</small></header>
              {state.waiting.map((id) => {
                const s = secById.get(id)!
                return (
                  <div key={id} className="my-queue">
                    <b>{course(s.cid)} <span className="num muted">{id}</span></b>
                    <ol>
                      {s.waitlist.map((sid, i) => {
                        const info = header.students.find((x) => x.sid === sid)!
                        return (
                          <li key={sid} className={sid === me.sid ? 'me' : ''}>
                            <span className="qpos num">{i + 1}</span>
                            <Initials sid={sid} tone={sid === me.sid ? 'me' : 'neutral'} />
                            <span>{sid === me.sid ? t('you') : student(sid)}</span>
                            <span className="pill">{level(info.level)}</span>
                            <span className="num muted small">{info.gpa.toFixed(2)}</span>
                          </li>
                        )
                      })}
                    </ol>
                  </div>
                )
              })}
            </section>
          )}
        </aside>
      </div>
    </>
  )
}
