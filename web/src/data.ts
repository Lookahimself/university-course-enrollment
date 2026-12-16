// Scenarios bundled with the site: the same text files the C++ program reads.
import demo from '../../examples/demo_term.txt?raw'
import brief from '../../examples/brief_sample.txt?raw'
import walkthrough from '../../examples/walkthrough_ts15.txt?raw'
import cascade from '../../examples/skip_cascade_close.txt?raw'

export interface Dataset { id: string; name: string; text: string; label: { ar: string; en: string } }

export const DATASETS: Dataset[] = [
  { id: 'demo', name: 'demo_term.txt', text: demo, label: { ar: 'أسبوع التسجيل في الكلية', en: 'Faculty registration week' } },
  { id: 'brief', name: 'brief_sample.txt', text: brief, label: { ar: 'مثال ملف المشروع §6.3', en: 'Project brief sample §6.3' } },
  { id: 'walk', name: 'walkthrough_ts15.txt', text: walkthrough, label: { ar: 'شرح الخطوة 15 §11', en: 'Brief walkthrough, timestep 15 §11' } },
  { id: 'cascade', name: 'skip_cascade_close.txt', text: cascade, label: { ar: 'تخطٍّ وتتابع وإغلاق', en: 'Skip, cascade and close' } },
]

export const DEFAULT_PERSONA = 'H2402'
