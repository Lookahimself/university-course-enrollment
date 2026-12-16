// "How it works": the brief's own sample replayed as a short story, then the rules
// and the data structures behind them, in plain words.
import { LayoutGroup } from 'motion/react'
import { useEffect, useState } from 'react'
import { DATASETS } from '../data'
import { useI18n } from '../i18n'
import { useClock, useLab } from '../session'
import { Gates, I, SectionCard, resultKind, type GateRow } from '../ui'

export function Guide({ go }: { go: (tab: 'portal' | 'lab') => void }) {
  const { lang, narrate, t } = useI18n()
  const ar = lang === 'ar'
  const lab = useLab()
  const [i, setI] = useState(0)
  const { load } = lab
  useEffect(() => {
    const d = DATASETS.find((x) => x.id === 'brief')!
    void load(d.text, d.name)
  }, [load])
  const frames = lab.run?.frames ?? []
  const frame = frames[Math.min(i, frames.length - 1)]
  const clock = useClock(frame)

  const captions = ar
    ? ['الفصل جاهز: ثلاث شعب وثلاثة طلاب، ولا أحد مسجّل بعد.', 'أول طلب: مقعد واحد في SEC1، فيأخذه أول من يطلب.', 'الشعبة ممتلئة، فيدخل الطالب الثاني الطابور بدل الرفض.', 'طالب ثالث يسجّل في SEC3 بدون مشكلة.', 'يحذف الأول مقعده، فيترقّى المنتظر تلقائياً في نفس اللحظة.', 'التبديل: يترك SEC3 ويأخذ SEC2 دفعة واحدة، أو لا يتغير شيء.']
    : ['The term is ready: three sections, three students, nobody enrolled yet.', 'First request: SEC1 has one seat, the first student takes it.', 'The section is full, so the second student joins the waitlist instead of being refused.', 'A third student enrolls in SEC3 without trouble.', 'The first student drops; the waiting student is promoted in the same instant.', 'A swap: leave SEC3 and take SEC2 in one move, or nothing changes.']

  const exampleGates: GateRow[] = ar
    ? [
        { key: 'gPrereq', state: 'pass', detail: 'هل أنجز الطالب كل متطلبات المقرر؟' },
        { key: 'gTime', state: 'pass', detail: 'هل يتداخل وقت الشعبة مع جدوله؟' },
        { key: 'gCredits', state: 'pass', detail: 'هل يتجاوز مجموع ساعاته الحد المسموح؟' },
        { key: 'gSeats', state: 'queue', detail: 'مقعد متاح = تسجيل، ممتلئة = طابور' },
      ]
    : [
        { key: 'gPrereq', state: 'pass', detail: 'Has the student completed every prerequisite?' },
        { key: 'gTime', state: 'pass', detail: 'Does the section overlap the timetable?' },
        { key: 'gCredits', state: 'pass', detail: 'Would the total pass the credit limit?' },
        { key: 'gSeats', state: 'queue', detail: 'A free seat enrolls, a full section queues' },
      ]

  const structures = [
    { name: ar ? 'طابور أولوية (Binary Heap)' : 'Priority queue (binary heap)', file: 'ds/PriorityQueue.h', cost: 'O(log n)',
      use: ar ? 'ترتيب الأحداث بالوقت، وترتيب كل طابور انتظار بالمستوى ثم الوقت ثم المعدل.' : 'Orders events by time, and each waitlist by level, then request time, then GPA.' },
    { name: ar ? 'جدول تجزئة (Hash Map)' : 'Hash map (separate chaining)', file: 'ds/HashMap.h', cost: ar ? 'O(1) بالمتوسط' : 'O(1) average',
      use: ar ? 'إيجاد أي طالب أو شعبة أو مقرر من رمزه مباشرة، وقوائم المسجّلين.' : 'Finds any student, section or course by its code, and holds the rosters.' },
    { name: ar ? 'شجرة فترات متوازنة (AVL Interval Tree)' : 'Balanced interval tree (AVL)', file: 'ds/IntervalSet.h', cost: 'O(log n)',
      use: ar ? 'جدول كل طالب. تكشف أي تعارض وقت قبل التسجيل.' : 'Each student’s timetable. Finds any time clash before enrolling.' },
    { name: ar ? 'رسم بياني موجّه (Digraph)' : 'Directed graph', file: 'ds/Digraph.h', cost: 'O(V + E)',
      use: ar ? 'المتطلبات السابقة. يكشف الحلقات (أ يتطلب ب وب يتطلب أ) بالبحث بالعمق.' : 'Prerequisites. Detects cycles (A needs B, B needs A) with depth-first search.' },
  ]

  const glossary = ar
    ? [['خطوة زمنية (TS)', 'لحظة في المحاكاة. كل الأحداث التي لها نفس الرقم تُنفّذ معاً بترتيب الملف.'], ['ترقية (Promote)', 'انتقال طالب من الطابور إلى مقعد تحرر، تلقائياً.'], ['تخطٍّ (Skip)', 'المنتظر الأول لا يصلح الآن (تعارض أو ساعات)، فيأخذ المقعد التالي المؤهل، ويبقى هو في مكانه.'], ['تبديل ذري (Atomic swap)', 'ترك شعبة وأخذ أخرى في عملية واحدة: إما تنجح كاملة أو لا يتغير شيء.'], ['ملف الإخراج', 'سطر لكل عملية بصيغة المشروع، ثم الإحصائيات.']]
    : [['Timestep (TS)', 'A moment in the simulation. Events with the same number run together, in file order.'], ['Promote', 'A student moves from the waitlist into a freed seat, automatically.'], ['Skip', 'The first in line cannot take the seat now (clash or credits), so the next eligible one does; the skipped student keeps their place.'], ['Atomic swap', 'Leave one section and take another in one operation: all of it happens, or nothing does.'], ['Output file', 'One line per operation in the project format, then the statistics.']]

  return (
    <div className="page guide">
      <section className="story-hero">
        <div className="story-copy">
          <h1 className="page-title">{ar ? 'النظام في دقيقة' : 'The system in a minute'}</h1>
          <p className="lead">{ar ? 'هذا مثال ملف المشروع نفسه، يشغّله المحرك أمامك. تقدّم خطوة بخطوة.' : 'This is the project brief’s own sample, run by the engine in front of you. Step through it.'}</p>
          <ol className="story-steps">
            {captions.map((c, k) => (
              <li key={k} className={k === i ? 'on' : k < i ? 'done' : ''}>
                <button onClick={() => setI(k)}><span className="num">{k === 0 ? '·' : frames[k]?.ts ?? k}</span>{c}</button>
              </li>
            ))}
          </ol>
          <div className="story-nav">
            <button className="btn quiet" disabled={i === 0} onClick={() => setI(i - 1)}>{t('prev')}</button>
            <button className="btn primary" disabled={i >= captions.length - 1} onClick={() => setI(i + 1)}>{t('next')}</button>
          </div>
        </div>
        <div className="story-stage">
          {frame && (
            <>
              <LayoutGroup>
                <div className="sec-grid tight">
                  {frame.sections.map((s) => <SectionCard key={s.id} sec={s} clock={clock} />)}
                </div>
              </LayoutGroup>
              <ul className="story-log">
                {frame.log.map((r, k) => <li key={k} className={resultKind(r)}><code className="num" dir="ltr">{r.text}</code> {narrate(r)}</li>)}
              </ul>
            </>
          )}
        </div>
      </section>

      <section className="guide-block">
        <div>
          <h2>{ar ? 'أربع بوابات لكل طلب' : 'Four gates for every request'}</h2>
          <p className="lead">{ar ? 'بنفس الترتيب الذي يطلبه ملف المشروع. أول بوابة تفشل توقف الطلب وتحدد سبب الرفض في ملف الإخراج.' : 'In the order the brief requires. The first gate that fails stops the request and names the reason in the output file.'}</p>
          <p className="muted">{ar ? 'في بوابة الطالب تشوف هذا الفحص لأي شعبة قبل ما تضغط سجّل.' : 'In the student portal you see this check for any section before you press Register.'}</p>
          <button className="btn primary" onClick={() => go('portal')}><I.student /> {t('portal')}</button>
        </div>
        <Gates rows={exampleGates} pre={null} />
      </section>

      <section className="guide-block">
        <div>
          <h2>{ar ? 'من يأخذ المقعد أولاً؟' : 'Who gets the seat first?'}</h2>
          <p className="lead">{ar ? 'المستوى الأعلى أولاً (رابع، ثالث، ثانٍ، أول). عند التساوي: الأسبق طلباً. ثم المعدل الأعلى.' : 'Higher level first (Senior, Junior, Sophomore, Freshman). On a tie: the earlier request. Then the higher GPA.'}</p>
        </div>
        <ol className="priority-demo">
          {(ar
            ? [['مستوى رابع', 'طلب في الخطوة 9', '2.80'], ['مستوى ثالث', 'طلب في الخطوة 3', '3.90'], ['مستوى ثالث', 'طلب في الخطوة 7', '3.95']]
            : [['Senior', 'asked at step 9', '2.80'], ['Junior', 'asked at step 3', '3.90'], ['Junior', 'asked at step 7', '3.95']]
          ).map(([l, w, g], k) => (
            <li key={k}><span className="qpos num">{k + 1}</span><b>{l}</b><span className="muted">{w}</span><span className="num muted">GPA {g}</span></li>
          ))}
        </ol>
      </section>

      <section className="guide-block col">
        <div>
          <h2>{ar ? 'تحت الغطاء: هياكل البيانات' : 'Under the hood: data structures'}</h2>
          <p className="lead">{ar ? 'كلها مكتوبة يدوياً بلغة \u2066C++17\u2069 بدون مكتبات جاهزة. نفس الكود يشغّل البرنامج في الطرفية وهذا الموقع.' : 'All written by hand in C++17, no library containers for the core. The same code runs the console program and this site.'}</p>
        </div>
        <div className="ds-grid">
          {structures.map((s) => (
            <article key={s.file} className="ds-card">
              <h3>{s.name}</h3>
              <p>{s.use}</p>
              <footer><code className="num" dir="ltr">{s.file}</code><span className="num">{s.cost}</span></footer>
            </article>
          ))}
        </div>
        <div className="pipeline" dir="ltr">
          <span>input.txt</span><I.last /><span className="core">C++ engine</span><I.last /><span>output.txt</span>
          <span className="pipe-split">C++ engine → WebAssembly → {ar ? 'هذا الموقع' : 'this site'}</span>
        </div>
      </section>

      <section className="guide-block col">
        <h2>{ar ? 'مصطلحات' : 'Glossary'}</h2>
        <dl className="glossary">
          {glossary.map(([k, v]) => <div key={k}><dt>{k}</dt><dd>{v}</dd></div>)}
        </dl>
        <button className="btn quiet" onClick={() => go('lab')}><I.lab /> {t('lab')}</button>
      </section>
    </div>
  )
}
