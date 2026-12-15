module.exports = [
  { type: 'heading', defaultValue: 'Gradient' },
  { type: 'text', defaultValue: 'The face shows a colour between Start (00:00) and End (23:59). Guess the time from it.' },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Colours' },
      { type: 'color', messageKey: 'StartColor', label: 'Start colour (00:00)', defaultValue: 'FF7417', allowGray: true, capabilities: ['COLOR'] },
      { type: 'color', messageKey: 'EndColor', label: 'End colour (23:59)', defaultValue: '0673FF', allowGray: true, capabilities: ['COLOR'] },
      { type: 'color', messageKey: 'StartColor', label: 'Start colour (00:00)', defaultValue: 'FFFFFF', allowGray: true, capabilities: ['BW'] },
      { type: 'color', messageKey: 'EndColor', label: 'End colour (23:59)', defaultValue: '000000', allowGray: true, capabilities: ['BW'] }
    ]
  },
  {
    type: 'section',
    items: [
      { type: 'heading', defaultValue: 'Reference border' },
      { type: 'toggle', messageKey: 'Border', label: 'Show reference border', defaultValue: false },
      { type: 'slider', messageKey: 'BorderWidth', label: 'Border thickness (px)', defaultValue: 5, min: 1, max: 30, step: 1 }
    ]
  },
  { type: 'submit', defaultValue: 'Save' }
];
