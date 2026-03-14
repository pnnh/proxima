const charsNumber = '0123456789'
const charsLetter = 'abcdefghijklmnopqrstuvwxyz'
const charsUppercaseLetter = 'ABCDEFGHIJKLMNOPQRSTUVWXYZ'
const charsSymbol = '~!@#$%^&*()_+=-[]}{;:,<>?/.'

export function randomString (chars: string, length: number) {
  length = length || 32
  const t = chars; const a = t.length; let n = ''
  for (let i = 0; i < length; i++) n += t.charAt(Math.floor(Math.random() * a))
  return n
}

interface randomPasswordOptions {
  number?: boolean
  letter?: boolean
  uppercaseLetter?: boolean
  symbol?: boolean
}

export function randomPassword (length: number, options: randomPasswordOptions) {
  let chars = ''
  if (options.number) {
    chars += charsNumber
  }
  if (options.letter) {
    chars += charsLetter
  }
  if (options.uppercaseLetter) {
    chars += charsUppercaseLetter
  }
  if (options.symbol) {
    chars += charsSymbol
  }
  if (chars.length < 1) {
    chars = charsNumber + charsLetter + charsUppercaseLetter
  }
  return randomString(chars, length)
}

interface RandomNumberOptions {
  min: number
  max: number
  decimals?: number
  count?: number
  allowDuplicates?: boolean
}

export function randomNumber(options: RandomNumberOptions): number {
  const { min, max, decimals = 0 } = options
  const random = Math.random() * (max - min) + min
  if (decimals === 0) {
    return Math.floor(random)
  }
  return Number(random.toFixed(decimals))
}

export function randomNumbers(options: RandomNumberOptions): number[] {
  const { count = 1, allowDuplicates = true } = options
  const results: number[] = []

  if (!allowDuplicates && options.decimals === 0) {
    const range = options.max - options.min + 1
    if (count > range) {
      throw new Error('Count cannot exceed range when duplicates are not allowed')
    }

    const availableNumbers = new Set<number>()
    for (let i = options.min; i <= options.max; i++) {
      availableNumbers.add(i)
    }

    while (results.length < count && availableNumbers.size > 0) {
      const arr = Array.from(availableNumbers)
      const randomIndex = Math.floor(Math.random() * arr.length)
      const selected = arr[randomIndex]
      results.push(selected)
      availableNumbers.delete(selected)
    }
  } else {
    for (let i = 0; i < count; i++) {
      const num = randomNumber(options)
      if (!allowDuplicates && results.includes(num)) {
        i--
        continue
      }
      results.push(num)
    }
  }

  return results
}

// Color generation types and functions
export type ColorFormat = 'hex' | 'rgb' | 'hsl'

export interface Color {
  hex: string
  rgb: string
  hsl: string
}

export interface RandomColorOptions {
  format?: ColorFormat
  count?: number
}

function rgbToHex(r: number, g: number, b: number): string {
  return '#' + [r, g, b].map(x => {
    const hex = x.toString(16)
    return hex.length === 1 ? '0' + hex : hex
  }).join('')
}

function rgbToHsl(r: number, g: number, b: number): string {
  r /= 255
  g /= 255
  b /= 255

  const max = Math.max(r, g, b)
  const min = Math.min(r, g, b)
  let h = 0, s = 0
  const l = (max + min) / 2

  if (max !== min) {
    const d = max - min
    s = l > 0.5 ? d / (2 - max - min) : d / (max + min)

    switch (max) {
      case r: h = ((g - b) / d + (g < b ? 6 : 0)) / 6; break
      case g: h = ((b - r) / d + 2) / 6; break
      case b: h = ((r - g) / d + 4) / 6; break
    }
  }

  return `hsl(${Math.round(h * 360)}, ${Math.round(s * 100)}%, ${Math.round(l * 100)}%)`
}

export function randomColor(): Color {
  const r = Math.floor(Math.random() * 256)
  const g = Math.floor(Math.random() * 256)
  const b = Math.floor(Math.random() * 256)

  return {
    hex: rgbToHex(r, g, b),
    rgb: `rgb(${r}, ${g}, ${b})`,
    hsl: rgbToHsl(r, g, b)
  }
}

export function randomColors(options: RandomColorOptions = {}): Color[] {
  const { count = 1 } = options
  const colors: Color[] = []

  for (let i = 0; i < count; i++) {
    colors.push(randomColor())
  }

  return colors
}
