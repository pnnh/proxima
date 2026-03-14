import { randomNumber, randomNumbers } from './rand'

// 测试单个随机数生成
console.log('=== 测试单个随机数生成 ===')
console.log('整数 (1-100):', randomNumber({ min: 1, max: 100, decimals: 0 }))
console.log('小数 (0-1, 2位):', randomNumber({ min: 0, max: 1, decimals: 2 }))
console.log('小数 (10-50, 3位):', randomNumber({ min: 10, max: 50, decimals: 3 }))

// 测试批量随机数生成
console.log('\n=== 测试批量随机数生成 ===')
console.log('5个整数 (1-10, 允许重复):', randomNumbers({ min: 1, max: 10, count: 5, decimals: 0, allowDuplicates: true }))
console.log('5个整数 (1-10, 不允许重复):', randomNumbers({ min: 1, max: 10, count: 5, decimals: 0, allowDuplicates: false }))
console.log('3个小数 (0-100, 2位):', randomNumbers({ min: 0, max: 100, count: 3, decimals: 2, allowDuplicates: true }))

console.log('\n✓ 所有测试完成')

