// Registrar: sections with live capacity / close / reopen (O and X events), the audit
// log, statistics in plain words, and input/output files in the project's exact format.
import { useMemo, useRef, useState } from 'react'
import type { Level, SectionState } from '../engine'
import { useI18n } from '../i18n'
import type { LiveTerm } from '../session'
import { useClock } from '../session'
import { Badge, I, SectionCard, Segmented, download, resultKind } from '../ui'

const LEVELS: Level[] = ['Senior', 'Junior', 'Sophomore', 'Freshman']

export function Registrar({ live, onReset }: { live: LiveTerm; onReset: () => void }) {
  const { t, narrate, level, lang } = useI18n()
  const ar = lang === 'ar'
  const term = live.term!
  const { frame, header } = term
  const clock = useClock(frame)
  const file = useRef<HTMLInputElement>(null)
  const [msg, setMsg] = useState<string | null>(null)
  const [filter, setFilter] = useState<'all' | 'ok' | 'wait' | 'bad' | 'info'>('all')
  const [raw, setRaw] = useState(false)

  const act = (line: (ts: number) => string) => {
    const r = live.act(line)
    setMsg(r.error ? r.error : r.log.map(narrate).join(' · '))
  }

  const st = frame.stats
  const avgWait = st.promotions ? st.latencySum / st.promotions : 0
  const prevented = st.conflicts.time + st.conflicts.prereq + st.conflicts.credits
  const open = frame.sections.filter((s) => s.active)
  const util = open.length ? open.reduce((a, s) => a + (s.capacity ? s.roster.length / s.capacity : 0), 0) / open.length : 0
  const log = useMemo(() => [...term.history].reverse().filter((r) => filter === 'all' || resultKind(r) === filter), [term.history, filter])

  const onFile = async (f: File | undefined) => {
    if (!f) return
    const ok = await live.load(await f.text(), f.name)
    setMsg(ok ? `${f.name} ✓` : null)
  }

  return (
    <div className="page registrar">
      <div className="toolbar">
        <div>
          <h1 className="page-title">{t('registrar')}</h1>
          <p className="muted"><bdi className="num">{term.source.name}</bdi> · {header.students.length} {ar ? 'طالباً' : 'students'} · {frame.sections.length} {ar ? 'شعبة' : 'sections'}</p>
        </div>
        <div className="toolbar-actions">
          <input ref={file} type="file" accept=".txt" hidden onChange={(e) => onFile(e.target.files?.[0])} />
          <button className="btn quiet" onClick={() => file.current?.click()}><I.upload /> {t('importIn')}</button>
          <button className="btn quiet" onClick={() => download('output.txt', live.output())}><I.download /> {t('exportOut')}</button>
          <button className="btn quiet" onClick={onReset}><I.reset /> {t('reset')}</button>
        </div>
      </div>
      {live.error && <p className="alert bad">{t('fileError')}: {live.error}</p>}
      {msg && <p className="alert" aria-live="polite">{msg}</p>}
      {header.meta.warnings.length > 0 && (
        <p className="alert wait">{t('warnings')}: {header.meta.warnings.join(' · ')}</p>
      )}

      <section className="stat-strip">
        <Stat value={`${st.enroll.ok}/${st.enroll.requests}`} label={ar ? 'طلبات تسجيل قُبلت فوراً' : 'enroll requests accepted at once'}
          note={ar ? `${st.enroll.waitlisted} دخلت الطابور، و${st.enroll.rejected} رُفضت` : `${st.enroll.waitlisted} went to a waitlist, ${st.enroll.rejected} refused`} />
        <Stat value={String(st.promotions)} label={ar ? 'ترقيات تلقائية من الطابور' : 'automatic promotions'}
          note={ar ? 'كل مقعد تحرر ذهب لصاحب الأولوية الأعلى المؤهل' : 'every freed seat went to the highest-priority eligible student'} />
        <Stat value={avgWait.toFixed(1)} label={ar ? 'متوسط الانتظار بالخطوات' : 'average wait in timesteps'}
          note={ar ? `أطول انتظار ${st.latencyMax} خطوات` : `longest wait ${st.latencyMax} steps`} />
        <Stat value={String(prevented)} label={ar ? 'تعارضات منعها النظام' : 'conflicts prevented'}
          note={ar ? `وقت ${st.conflicts.time} · متطلب ${st.conflicts.prereq} · ساعات ${st.conflicts.credits}` : `time ${st.conflicts.time} · prereq ${st.conflicts.prereq} · credits ${st.conflicts.credits}`} />
        <Stat value={`${Math.round(util * 100)}%`} label={ar ? 'متوسط امتلاء الشعب المفتوحة' : 'average fill of open sections'}
          note={ar ? `${open.length} شعبة مفتوحة` : `${open.length} open sections`} />
      </section>

      <div className="reg-grid">
        <section>
          <header className="panel-head bare"><h2>{t('sections')}</h2><small className="muted">{ar ? 'تعديل السعة يرسل حدث O، والإغلاق يرسل حدث X' : 'Capacity changes send an O event, closing sends X'}</small></header>
          <div className="sec-grid">
            {frame.sections.map((s) => (
              <SectionCard key={s.id} sec={s} clock={clock}>
                <SectionControls sec={s} onApply={(cap) => act((ts) => `O ${ts} ${s.id} ${s.cid} ${cap} ${s.start} ${s.end}`)}
                  onClose={() => act((ts) => `X ${ts} ${s.id}`)} />
              </SectionCard>
            ))}
            <NewSection courses={header.courses.map((c) => c.cid)} existing={frame.sections} clock={clock}
              onOpen={(id, cid, cap, a, b) => act((ts) => `O ${ts} ${id} ${cid} ${cap} ${a} ${b}`)} />
          </div>
        </section>

        <aside className="side-col">
          <section className="panel">
            <header className="panel-head"><h2>{ar ? 'العدالة حسب المستوى' : 'Fairness by level'}</h2><small className="muted">{ar ? 'نسبة القبول الفوري / النهائي' : 'accepted at once / in the end'}</small></header>
            {LEVELS.map((l) => {
              const b = st.byLevel[l]
              const now = b.requests ? b.ok / b.requests : 0
              const end = b.requests ? (b.ok + b.promoted) / b.requests : 0
              return (
                <div key={l} className="fair-row">
                  <span>{level(l)}</span>
                  <i className="meter two"><i style={{ inlineSize: `${end * 100}%` }} /><i style={{ inlineSize: `${now * 100}%` }} /></i>
                  <span className="num small">{b.requests ? `${Math.round(now * 100)}% / ${Math.round(end * 100)}%` : '—'}</span>
                </div>
              )
            })}
          </section>

          <section className="panel audit">
            <header className="panel-head">
              <h2>{t('audit')}</h2>
              <button className="link" onClick={() => setRaw(!raw)}>{raw ? (ar ? 'نص مشروح' : 'Plain words') : 'output.txt'}</button>
            </header>
            <Segmented label={t('audit')} value={filter} onChange={setFilter} options={[
              { v: 'all', label: ar ? 'الكل' : 'All' },
              { v: 'ok', label: 'OK' },
              { v: 'wait', label: ar ? 'انتظار' : 'Wait' },
              { v: 'bad', label: ar ? 'رفض' : 'Rejected' },
              { v: 'info', label: ar ? 'ترقية' : 'Promote' },
            ]} />
            <ol className="audit-list">
              {log.slice(0, 120).map((r, i) => (
                <li key={`${r.ts}-${i}-${r.text}`} className={resultKind(r)}>
                  <span className="num ts">{r.ts}</span>
                  {raw ? <code className="num">{r.text}</code> : <span>{narrate(r)}</span>}
                  {!raw && <Badge kind={resultKind(r)}>{r.result}</Badge>}
                </li>
              ))}
            </ol>
          </section>
        </aside>
      </div>
    </div>
  )
}

function Stat({ value, label, note }: { value: string; label: string; note: string }) {
  return (
    <div className="stat">
      <b className="num">{value}</b>
      <span>{label}</span>
      <small className="muted">{note}</small>
    </div>
  )
}

function SectionControls({ sec, onApply, onClose }: { sec: SectionState; onApply: (cap: number) => void; onClose: () => void }) {
  const { t } = useI18n()
  const [cap, setCap] = useState(sec.capacity)
  const [seen, setSeen] = useState(sec.capacity)
  if (seen !== sec.capacity) { setSeen(sec.capacity); setCap(sec.capacity) }
  return (
    <div className="sec-controls">
      <div className="stepper" role="group" aria-label={t('resize')}>
        <button aria-label="-1" onClick={() => setCap(Math.max(0, cap - 1))}><I.minus size={14} /></button>
        <span className="num">{cap}</span>
        <button aria-label="+1" onClick={() => setCap(cap + 1)}><I.plus size={14} /></button>
      </div>
      {sec.active ? (
        <>
          <button className="btn small primary" disabled={cap === sec.capacity} onClick={() => onApply(cap)}>{t('apply')}</button>
          <button className="btn small danger" onClick={onClose}>{t('closeSection')}</button>
        </>
      ) : (
        <button className="btn small primary" onClick={() => onApply(cap)}>{t('reopen')}</button>
      )}
    </div>
  )
}

function NewSection({ courses, existing, clock, onOpen }: {
  courses: string[]; existing: SectionState[]; clock: ReturnType<typeof useClock>
  onOpen: (id: string, cid: string, cap: number, start: number, end: number) => void
}) {
  const { t, course } = useI18n()
  const [cid, setCid] = useState(courses[0] ?? '')
  const suggest = (c: string) => {
    for (const L of 'ABCDEFGH') if (!existing.some((s) => s.id === `${c}${L}`)) return `${c}${L}`
    return `${c}X`
  }
  const [id, setId] = useState(suggest(courses[0] ?? ''))
  // after a successful open, move on to the next free letter (typing an existing id stays allowed)
  const [sent, setSent] = useState<string | null>(null)
  if (sent && existing.some((s) => s.id === sent)) { setSent(null); if (id === sent) setId(suggest(cid)) }
  const [cap, setCap] = useState(2)
  const [start, setStart] = useState(clock.hhmm ? 1430 : 1)
  const [end, setEnd] = useState(clock.hhmm ? 1545 : 2)
  return (
    <form className="sec-card new" onSubmit={(e) => { e.preventDefault(); onOpen(id.trim(), cid, cap, start, end); setSent(id.trim()) }}>
      <header><div><h3>{t('openSection')}</h3><span className="muted num small">O TS {id} {cid} {cap} {start} {end}</span></div></header>
      <label>{t('course')}
        <select value={cid} onChange={(e) => { setCid(e.target.value); setId(suggest(e.target.value)) }}>
          {courses.map((c) => <option key={c} value={c}>{course(c)} · {c}</option>)}
        </select>
      </label>
      <div className="form-row">
        <label>{t('section')}<input value={id} onChange={(e) => setId(e.target.value.replace(/\s/g, ''))} required /></label>
        <label>{t('resize')}<input type="number" min={0} value={cap} onChange={(e) => setCap(Number(e.target.value))} /></label>
      </div>
      <div className="form-row">
        <label>{t('start')}<input type="number" value={start} onChange={(e) => setStart(Number(e.target.value))} /></label>
        <label>{t('end')}<input type="number" value={end} onChange={(e) => setEnd(Number(e.target.value))} /></label>
      </div>
      <button className="btn primary" type="submit"><I.plus /> {t('openSection')}</button>
    </form>
  )
}
