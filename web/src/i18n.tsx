// Arabic / English copy, sample-data names and formatting. Codes (DS201A, H2402)
// stay as they are in both languages: they are what the input and output files use.
import { createContext, useContext } from 'react'
import type { Level, LogRec } from './engine'

export type Lang = 'ar' | 'en'
type Pair = { ar: string; en: string }

// Sample data only: fictional students, course titles in the style of an AI faculty.
const COURSE_NAMES: Record<string, Pair> = {
  PRG101: { ar: 'البرمجة 1', en: 'Programming 1' },
  DS201: { ar: 'هياكل البيانات', en: 'Data Structures' },
  ALG301: { ar: 'تصميم الخوارزميات', en: 'Algorithm Design' },
  ML310: { ar: 'تعلّم الآلة', en: 'Machine Learning' },
  MTH101: { ar: 'تفاضل وتكامل 1', en: 'Calculus 1' },
  MTH201: { ar: 'الجبر الخطي', en: 'Linear Algebra' },
  PHY101: { ar: 'الفيزياء العامة', en: 'General Physics' },
  ENG101: { ar: 'الإنجليزية التقنية', en: 'Technical English' },
}
const STUDENT_NAMES: Record<string, Pair> = {
  H2401: { ar: 'عمر خالد', en: 'Omar Khaled' },
  H2402: { ar: 'يوسف عادل', en: 'Youssef Adel' },
  H2403: { ar: 'مريم حسن', en: 'Mariam Hassan' },
  H2404: { ar: 'أحمد سمير', en: 'Ahmed Samir' },
  H2405: { ar: 'نور السيد', en: 'Nour Elsayed' },
  H2406: { ar: 'سلمى طارق', en: 'Salma Tarek' },
  H2407: { ar: 'كريم مصطفى', en: 'Karim Mostafa' },
  H2408: { ar: 'هنا إبراهيم', en: 'Hana Ibrahim' },
  H2409: { ar: 'زياد أشرف', en: 'Ziad Ashraf' },
  H2410: { ar: 'فريدة مجدي', en: 'Farida Magdy' },
  H2411: { ar: 'مصطفى نبيل', en: 'Mostafa Nabil' },
  H2412: { ar: 'سارة فتحي', en: 'Sara Fathy' },
  H2413: { ar: 'علي هشام', en: 'Ali Hesham' },
  H2414: { ar: 'ليلى محمود', en: 'Laila Mahmoud' },
  H2415: { ar: 'حمزة وليد', en: 'Hamza Walid' },
  H2416: { ar: 'جنى شريف', en: 'Jana Sherif' },
}
const LEVELS: Record<Level, Pair> = {
  Senior: { ar: 'مستوى رابع', en: 'Senior' },
  Junior: { ar: 'مستوى ثالث', en: 'Junior' },
  Sophomore: { ar: 'مستوى ثانٍ', en: 'Sophomore' },
  Freshman: { ar: 'مستوى أول', en: 'Freshman' },
}

const D = {
  portal: { ar: 'بوابة الطالب', en: 'Student portal' },
  registrar: { ar: 'شؤون الطلاب', en: 'Registrar' },
  lab: { ar: 'مختبر المحاكاة', en: 'Simulation lab' },
  guide: { ar: 'كيف يعمل النظام', en: 'How it works' },
  faculty: { ar: 'كلية الذكاء الاصطناعي', en: 'Faculty of Artificial Intelligence' },
  system: { ar: 'نظام التسجيل في المقررات', en: 'Course registration' },
  disclaimer: {
    ar: 'مشروع طلابي لمادة هياكل البيانات · بيانات تجريبية بأسماء خيالية · ليس نظاماً رسمياً لجامعة حورس',
    en: 'Student project for a Data Structures course · sample data with fictional names · not an official Horus University system',
  },
  engineNote: { ar: 'كل قرار هنا يصدر من محرك \u2066C++\u2069 نفسه، مترجماً إلى WebAssembly.', en: 'Every decision here comes from the same C++ engine, compiled to WebAssembly.' },
  step: { ar: 'الخطوة الزمنية', en: 'Timestep' },
  loading: { ar: 'تشغيل المحرك…', en: 'Starting the engine…' },
  hello: { ar: 'أهلاً', en: 'Hello' },
  gpa: { ar: 'المعدل', en: 'GPA' },
  browseAs: { ar: 'تصفّح كطالب', en: 'Browse as' },
  credits: { ar: 'الساعات المسجّلة', en: 'Credit hours' },
  enrolledCount: { ar: 'مقررات مسجّلة', en: 'Courses enrolled' },
  waitingCount: { ar: 'في الانتظار', en: 'On waitlists' },
  completedCount: { ar: 'مقررات منجزة', en: 'Courses completed' },
  myDay: { ar: 'يومك الدراسي', en: 'Your day' },
  myDayNote: { ar: 'ملف الإدخال يحدد بداية ونهاية كل شعبة، بدون أيام', en: 'The input gives each section a start and end time, not days' },
  catalog: { ar: 'المقررات المطروحة', en: 'Courses on offer' },
  catalogNote: { ar: 'اختر شعبة لترى نتيجة الفحص قبل أن تسجّل', en: 'Pick a section to see the checks before you register' },
  noPrereq: { ar: 'بدون متطلب', en: 'No prerequisite' },
  hours: { ar: 'ساعات', en: 'credits' },
  seats: { ar: 'مقاعد', en: 'seats' },
  queue: { ar: 'الطابور', en: 'Waitlist' },
  empty: { ar: 'فارغ', en: 'empty' },
  closed: { ar: 'مغلقة', en: 'Closed' },
  register: { ar: 'سجّل', en: 'Register' },
  joinQueue: { ar: 'انضم للطابور', en: 'Join waitlist' },
  drop: { ar: 'احذف', en: 'Drop' },
  leaveQueue: { ar: 'اخرج من الطابور', en: 'Leave waitlist' },
  swapHere: { ar: 'بدّل إلى هذه', en: 'Swap to this' },
  enrolled: { ar: 'مسجّل', en: 'Enrolled' },
  waiting: { ar: 'تنتظر', en: 'Waiting' },
  checks: { ar: 'فحص الطلب', en: 'Request check' },
  checksIntro: { ar: 'يمر كل طلب على أربع بوابات بالترتيب، ويقف عند أول بوابة تفشل.', en: 'Every request passes four gates in order and stops at the first one that fails.' },
  pickSection: { ar: 'اختر شعبة من القائمة لترى فحصها هنا.', en: 'Pick a section from the list to see its checks here.' },
  gPrereq: { ar: 'المتطلبات السابقة', en: 'Prerequisites' },
  gTime: { ar: 'تعارض الوقت', en: 'Time conflict' },
  gCredits: { ar: 'حد الساعات', en: 'Credit limit' },
  gSeats: { ar: 'المقاعد', en: 'Seats' },
  pass: { ar: 'نجح', en: 'Pass' },
  fail: { ar: 'فشل', en: 'Fail' },
  notReached: { ar: 'لم يُفحص', en: 'Not reached' },
  queueGate: { ar: 'طابور', en: 'Queue' },
  result: { ar: 'النتيجة', en: 'Result' },
  lastResult: { ar: 'آخر طلب', en: 'Last request' },
  priorityRule: { ar: 'الأولوية: المستوى الأعلى، ثم الأسبق طلباً، ثم المعدل الأعلى', en: 'Priority: higher level, then earlier request, then higher GPA' },
  you: { ar: 'أنت', en: 'You' },
  reset: { ar: 'ابدأ الفصل من جديد', en: 'Restart the term' },
  sections: { ar: 'الشعب', en: 'Sections' },
  audit: { ar: 'سجل العمليات', en: 'Audit log' },
  statsTitle: { ar: 'الإحصائيات', en: 'Statistics' },
  exportOut: { ar: 'تنزيل output.txt', en: 'Download output.txt' },
  importIn: { ar: 'فتح ملف input.txt', en: 'Open input.txt' },
  openSection: { ar: 'فتح شعبة', en: 'Open a section' },
  resize: { ar: 'السعة', en: 'Capacity' },
  closeSection: { ar: 'أغلق', en: 'Close' },
  reopen: { ar: 'أعد الفتح', en: 'Reopen' },
  apply: { ar: 'طبّق', en: 'Apply' },
  course: { ar: 'المقرر', en: 'Course' },
  section: { ar: 'الشعبة', en: 'Section' },
  time: { ar: 'الوقت', en: 'Time' },
  start: { ar: 'البداية', en: 'Start' },
  end: { ar: 'النهاية', en: 'End' },
  play: { ar: 'تشغيل', en: 'Play' },
  pause: { ar: 'إيقاف', en: 'Pause' },
  next: { ar: 'الخطوة التالية', en: 'Next step' },
  prev: { ar: 'الخطوة السابقة', en: 'Previous step' },
  toStart: { ar: 'إلى البداية', en: 'To start' },
  toEnd: { ar: 'إلى النهاية', en: 'To end' },
  speed: { ar: 'السرعة', en: 'Speed' },
  scenario: { ar: 'السيناريو', en: 'Scenario' },
  whatHappened: { ar: 'ماذا حدث في هذه الخطوة', en: 'What happened in this step' },
  nothingYet: { ar: 'قبل أول حدث. شغّل المحاكاة أو تقدّم خطوة.', en: 'Before the first event. Press play or step forward.' },
  board: { ar: 'اللوحة', en: 'Board' },
  output: { ar: 'ملف الإخراج', en: 'Output file' },
  interactive: { ar: 'الوضع التفاعلي', en: 'Interactive mode' },
  silent: { ar: 'الوضع الصامت', en: 'Silent mode' },
  runSilent: { ar: 'شغّل الكل مرة واحدة', en: 'Run everything at once' },
  passedOver: { ar: 'تخطّاه النظام', en: 'passed over' },
  waited: { ar: 'انتظر', en: 'waited' },
  steps: { ar: 'خطوات', en: 'steps' },
  light: { ar: 'فاتح', en: 'Light' },
  dark: { ar: 'داكن', en: 'Dark' },
  langName: { ar: 'English', en: 'العربية' },
  fileError: { ar: 'تعذّر قراءة الملف', en: 'Could not read the file' },
  warnings: { ar: 'تنبيهات المحرك', en: 'Engine warnings' },
} satisfies Record<string, Pair>

export type Key = keyof typeof D

// Engine reasons -> one plain sentence each.
const REASONS: Record<string, Pair> = {
  Prereq: { ar: 'متطلب سابق غير مُنجز', en: 'a prerequisite is missing' },
  Conflict: { ar: 'وقتها يتعارض مع شعبة في جدوله', en: 'it clashes with a section in the timetable' },
  Credits: { ar: 'تتجاوز حد الساعات المسموح', en: 'it would pass the credit limit' },
  Duplicate: { ar: 'يوجد تسجيل أو انتظار سابق في هذا المقرر', en: 'already enrolled or waiting in this course' },
  Closed: { ar: 'الشعبة مغلقة', en: 'the section is closed' },
  Full: { ar: 'الشعبة الجديدة ممتلئة (التبديل لا ينتظر)', en: 'the target section is full (a swap never waits)' },
  Unknown: { ar: 'رمز طالب أو شعبة غير معروف', en: 'unknown student or section code' },
  NotEnrolled: { ar: 'لا يوجد تسجيل في هذه الشعبة', en: 'not enrolled in that section' },
  Invalid: { ar: 'طلب غير صالح', en: 'invalid request' },
  Exists: { ar: 'الشعبة موجودة بوقت أو مقرر مختلف', en: 'the section exists with another course or time' },
  Capacity: { ar: 'السعة أقل من عدد المسجّلين', en: 'capacity below the current roster' },
}

export interface I18n {
  lang: Lang
  dir: 'rtl' | 'ltr'
  t: (k: Key) => string
  course: (cid: string) => string
  student: (sid: string) => string
  level: (l: Level) => string
  reason: (r: string) => string
  narrate: (r: LogRec) => string
}

export function makeI18n(lang: Lang): I18n {
  const pick = (p: Pair) => p[lang]
  const course = (cid: string) => (COURSE_NAMES[cid] ? pick(COURSE_NAMES[cid]) : cid)
  const student = (sid: string) => (STUDENT_NAMES[sid] ? pick(STUDENT_NAMES[sid]) : sid)
  const reason = (r: string) => (REASONS[r] ? pick(REASONS[r]) : r)
  const sec = (id: string) => id
  const ar = lang === 'ar'
  const narrate = (r: LogRec): string => {
    const who = r.sid === '-' ? '' : student(r.sid)
    const [from, to] = r.sec.split('->')
    switch (r.action) {
      case 'Enroll':
        if (r.result === 'OK') return ar ? `تم تسجيل ${who} في ${sec(r.sec)}` : `${who} enrolled in ${r.sec}`
        if (r.result === 'Waitlisted') return ar ? `تمت إضافة ${who} إلى طابور ${sec(r.sec)} لأن الشعبة ممتلئة` : `${who} joined the ${r.sec} waitlist: it is full`
        return ar ? `رُفض طلب ${who} في ${sec(r.sec)}: ${reason(r.reason)}` : `${who} was refused ${r.sec}: ${reason(r.reason)}`
      case 'Drop':
        if (r.result === 'OK' && r.reason === 'LeftWaitlist') return ar ? `تمت إزالة ${who} من طابور ${r.sec}` : `${who} left the ${r.sec} waitlist`
        if (r.result === 'OK') return ar ? `تم حذف ${r.sec} من جدول ${who}، فتحرر مقعد` : `${who} dropped ${r.sec}, a seat opened`
        return ar ? `رُفض طلب حذف ${r.sec} لـ ${who}: ${reason(r.reason)}` : `${who} could not drop ${r.sec}: ${reason(r.reason)}`
      case 'Promote':
        if (!r.waited) return ar ? `تمت ترقية ${who} تلقائياً من الطابور إلى ${r.sec} في نفس الخطوة` : `${who} moved up from the waitlist into ${r.sec} in the same step`
        return ar
          ? `تمت ترقية ${who} تلقائياً من الطابور إلى ${r.sec} بعد انتظار ${r.waited === 1 ? 'خطوة واحدة' : r.waited === 2 ? 'خطوتين' : `${r.waited} ${r.waited <= 10 ? 'خطوات' : 'خطوة'}`}`
          : `${who} moved up from the waitlist into ${r.sec} after ${r.waited} step${r.waited === 1 ? '' : 's'}`
      case 'Swap':
        if (r.result === 'OK') return ar ? `تم تبديل ${who} من ${from} إلى ${to} دفعة واحدة` : `${who} swapped ${from} for ${to} in one move`
        return ar ? `رُفض تبديل ${who} من ${from} إلى ${to}: ${reason(r.reason)}. لم يتغير الجدول` : `${who}'s swap ${from} → ${to} was refused: ${reason(r.reason)}. Nothing changed`
      case 'Open':
        if (r.result !== 'OK') return ar ? `تعذّر فتح ${r.sec}: ${reason(r.reason)}` : `${r.sec} could not open: ${reason(r.reason)}`
        if (r.reason === 'Resized') return ar ? `تغيّرت سعة ${r.sec}` : `${r.sec} capacity changed`
        if (r.reason === 'Reopened') return ar ? `أُعيد فتح ${r.sec}` : `${r.sec} reopened`
        return ar ? `فُتحت شعبة جديدة ${r.sec}` : `New section ${r.sec} opened`
      case 'Close':
        if (r.reason === 'Dropped') return ar ? `تمت إزالة ${who} من ${r.sec} لأنها أُغلقت` : `${who} was removed from ${r.sec}: it closed`
        if (r.reason === 'SectionClosed') return ar ? `أُلغي انتظار ${who} في ${r.sec} لأنها أُغلقت` : `${who}'s place on the ${r.sec} waitlist was cancelled`
        if (r.result === 'OK') return ar ? `أُغلقت الشعبة ${r.sec}` : `${r.sec} closed`
        return ar ? `تعذّر إغلاق ${r.sec}: ${reason(r.reason)}` : `${r.sec} could not close: ${reason(r.reason)}`
    }
    return r.text
  }
  return {
    lang,
    dir: ar ? 'rtl' : 'ltr',
    t: (k) => pick(D[k]),
    course,
    student,
    level: (l) => pick(LEVELS[l]),
    reason,
    narrate,
  }
}

export const I18nContext = createContext<I18n>(makeI18n('ar'))
export const useI18n = () => useContext(I18nContext)

// Times: HHMM when the file uses clock times (800 = 08:00), plain numbers otherwise.
export function makeClock(values: number[]) {
  const hhmm = values.some((v) => v >= 100) && values.every((v) => v % 100 < 60)
  const fmt = (v: number) => (hhmm ? `${Math.floor(v / 100)}:${String(v % 100).padStart(2, '0')}` : String(v))
  return {
    hhmm,
    // "8:00–9:15" wrapped in LRI…PDI so Arabic text never flips it to "9:15–8:00"
    range: (a: number, b: number) => `\u2066${fmt(a)}–${fmt(b)}\u2069`,
    fmt: (v: number) => (hhmm ? `${Math.floor(v / 100)}:${String(v % 100).padStart(2, '0')}` : String(v)),
    minutes: (v: number) => (hhmm ? Math.floor(v / 100) * 60 + (v % 100) : v),
  }
}
export type Clock = ReturnType<typeof makeClock>
