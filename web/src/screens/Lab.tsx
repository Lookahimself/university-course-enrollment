// Simulation lab: the project's own run, visible. Interactive mode steps through the
// timesteps like the console does; silent mode runs everything and shows output.txt.
import { LayoutGroup } from 'motion/react'
import { useEffect, useRef, useState } from 'react'
import { DATASETS } from '../data'
import { useI18n } from '../i18n'
import { useClock, useLab } from '../session'
import { Badge, I, SectionCard, Segmented, download, resultKind } from '../ui'

const SPEEDS = [0.5, 1, 2, 4]

export function Lab({ step, setStep }: { step: number; setStep: (n: number) => void }) {
  const { t, narrate, student, reason, lang } = useI18n()
  const ar = lang === 'ar'
  const lab = useLab()
  const [ds, setDs] = useState(DATASETS[0].id)
  const [mode, setMode] = useState<'interactive' | 'silent'>('interactive')
  const [playing, setPlaying] = useState(false)
  const [speed, setSpeed] = useState(1)
  const file = useRef<HTMLInputElement>(null)
  const { load } = lab

  useEffect(() => {
    const d = DATASETS.find((x) => x.id === ds)
    if (d) void load(d.text, d.name)
  }, [ds, load])

  const run = lab.run
  const last = run ? run.frames.length - 1 : 0
  const index = Math.min(step, last)
  const frame = run?.frames[index]
  const clock = useClock(frame)
  const isPlaying = playing && index < last

  useEffect(() => {
    if (!isPlaying) return
    const id = window.setTimeout(() => setStep(index + 1), 1100 / speed)
    return () => window.clearTimeout(id)
  }, [isPlaying, index, speed, setStep])

  useEffect(() => {
    const onKey = (e: KeyboardEvent) => {
      if ((e.target as HTMLElement).closest('input, select, textarea')) return
      if (e.key === ' ') { e.preventDefault(); setPlaying((p) => !p) }
      const fwd = ar ? 'ArrowLeft' : 'ArrowRight'
      const back = ar ? 'ArrowRight' : 'ArrowLeft'
      if (e.key === fwd) setStep(Math.min(last, index + 1))
      if (e.key === back) setStep(Math.max(0, index - 1))
    }
    window.addEventListener('keydown', onKey)
    return () => window.removeEventListener('keydown', onKey)
  }, [ar, index, last, setStep])

  if (!run || !frame) return <div className="page"><p className="muted">{lab.error ?? t('loading')}</p></div>

  const promoted = new Set(frame.log.filter((r) => r.action === 'Promote').map((r) => r.sid))

  return (
    <div className="page lab">
      <div className="toolbar">
        <div>
          <h1 className="page-title">{t('lab')}</h1>
          <p className="muted">{ar ? 'نفس ملف الإدخال الذي يقرؤه برنامج \u2066C++\u2069، خطوة بخطوة' : 'The same input file the C++ program reads, step by step'}</p>
        </div>
        <div className="toolbar-actions">
          <label className="select-label">
            <span className="muted small">{t('scenario')}</span>
            <select value={ds} onChange={(e) => { setDs(e.target.value); setStep(0); setPlaying(false) }}>
              {DATASETS.map((d) => <option key={d.id} value={d.id}>{d.label[lang]} · {d.name}</option>)}
              {!DATASETS.some((d) => d.id === ds) && <option value={ds}>{run.name}</option>}
            </select>
          </label>
          <input ref={file} type="file" accept=".txt" hidden onChange={async (e) => {
            const f = e.target.files?.[0]
            if (!f) return
            await load(await f.text(), f.name)
            setDs(`file:${f.name}`); setStep(0); setPlaying(false)
          }} />
          <button className="btn quiet" onClick={() => file.current?.click()}><I.upload /> {t('importIn')}</button>
          <Segmented label={t('interactive')} value={mode} onChange={(m) => { setMode(m); if (m === 'silent') { setPlaying(false); setStep(last) } }}
            options={[{ v: 'interactive', label: t('interactive') }, { v: 'silent', label: t('silent') }]} />
        </div>
      </div>
      {lab.error && <p className="alert bad">{t('fileError')}: {lab.error}</p>}

      {mode === 'interactive' && (
        <section className="transport panel">
          <div className="clock">
            <span className="muted small">{t('step')}</span>
            <b className="num">{frame.ts}</b>
            <span className="muted small num">{index}/{last}</span>
          </div>
          <div className="controls">
            <button className="icon-btn" aria-label={t('toStart')} onClick={() => { setStep(0); setPlaying(false) }}><I.reset /></button>
            <button className="icon-btn flip" aria-label={t('prev')} disabled={index === 0} onClick={() => setStep(index - 1)}><I.prev /></button>
            <button className="icon-btn play" aria-label={isPlaying ? t('pause') : t('play')} onClick={() => { if (index >= last) setStep(0); setPlaying(!isPlaying) }}>
              {isPlaying ? <I.pause /> : <I.play className="flip" />}
            </button>
            <button className="icon-btn flip" aria-label={t('next')} disabled={index >= last} onClick={() => setStep(index + 1)}><I.next /></button>
          </div>
          <div className="scrub" role="group" aria-label={t('step')}>
            {run.frames.map((f, i) => {
              const bad = f.log.some((r) => r.result === 'Rejected')
              const promo = f.log.some((r) => r.action === 'Promote')
              return (
                <button key={i} className={`tick ${i === index ? 'on' : ''} ${i < index ? 'past' : ''}`} onClick={() => setStep(i)} aria-label={`${t('step')} ${f.ts}`}>
                  <i style={{ blockSize: `${Math.min(100, 18 + f.log.length * 16)}%` }} className={bad ? 'bad' : ''} />
                  {promo && <em aria-hidden="true" />}
                </button>
              )
            })}
          </div>
          <Segmented label={t('speed')} value={String(speed)} onChange={(v) => setSpeed(Number(v))} options={SPEEDS.map((s) => ({ v: String(s), label: <span dir="ltr">{s}×</span> }))} />
        </section>
      )}

      <div className="lab-grid">
        {mode === 'interactive' ? (
          <LayoutGroup>
            <div className="sec-grid">
              {frame.sections.map((s) => <SectionCard key={s.id} sec={s} clock={clock} flash={promoted} />)}
            </div>
          </LayoutGroup>
        ) : (
          <section className="panel output">
            <header className="panel-head">
              <h2>output.txt</h2>
              <button className="btn quiet small" onClick={() => download('output.txt', run.output)}><I.download size={16} /> {t('exportOut')}</button>
            </header>
            <pre dir="ltr">{run.output}</pre>
          </section>
        )}

        <aside className="side-col">
          <section className="panel narrator">
            <header className="panel-head">
              <h2>{t('whatHappened')}</h2>
              <small className="muted">{t('step')} <span className="num">{frame.ts}</span></small>
            </header>
            {index === 0 && <p className="muted lead">{t('nothingYet')}</p>}
            <ol className="story">
              {frame.log.map((r, i) => (
                <li key={i} className={resultKind(r)}>
                  <span className="story-mark">{r.action === 'Promote' ? <I.up size={15} /> : r.result === 'Rejected' ? <I.cross size={15} /> : r.result === 'Waitlisted' ? <I.queue size={15} /> : r.action === 'Swap' ? <I.swap size={15} /> : <I.check size={15} />}</span>
                  <div>
                    <p>{narrate(r)}</p>
                    <code className="num" dir="ltr">{r.text}</code>
                  </div>
                </li>
              ))}
              {frame.skips.map((s, i) => (
                <li key={`s${i}`} className="skip">
                  <span className="story-mark"><I.skip size={15} /></span>
                  <div>
                    <p>{ar ? `تخطّى النظام ${student(s.sid)} في طابور ${s.sec}: ${reason(s.reason)}، مع حفظ الترتيب في الطابور` : `${student(s.sid)} was passed over on the ${s.sec} waitlist: ${reason(s.reason)}. They keep their place`}</p>
                  </div>
                </li>
              ))}
            </ol>
            {mode === 'silent' && (
              <p className="muted small">{ar ? `اكتملت ${last} خطوة زمنية و${run.header.meta.totalEvents} حدثاً.` : `${last} timesteps and ${run.header.meta.totalEvents} events processed.`}</p>
            )}
          </section>
          <section className="panel">
            <header className="panel-head"><h2>{ar ? 'ملخص الآن' : 'So far'}</h2></header>
            <div className="mini-stats">
              <span><Badge kind="ok">OK</Badge> <b className="num">{frame.stats.enroll.ok}</b></span>
              <span><Badge kind="wait">{ar ? 'انتظار' : 'Waitlisted'}</Badge> <b className="num">{frame.stats.enroll.waitlisted}</b></span>
              <span><Badge kind="bad">{ar ? 'رفض' : 'Rejected'}</Badge> <b className="num">{frame.stats.enroll.rejected + frame.stats.swap.rejected}</b></span>
              <span><Badge kind="info">{ar ? 'ترقية' : 'Promoted'}</Badge> <b className="num">{frame.stats.promotions}</b></span>
            </div>
          </section>
        </aside>
      </div>
    </div>
  )
}
