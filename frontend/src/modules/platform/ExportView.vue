<template>
  <div class="page">
    <div class="page-head">
      <div>
        <h2 class="page-title">导出记录</h2>
        <p class="page-tip">一键导出访客表、异常事件表两张工作表，便于在 Excel 中查看或归档。</p>
      </div>
    </div>

    <section class="panel export-panel">
      <div class="export-icon">XLSX</div>
      <div class="export-text">
        <h3 class="panel-title">访客表 + 异常事件表</h3>
        <p>
          工作簿包含“访客表”和“异常事件表”两个工作表。访客表包含记录编号、访客姓名、手机号、单位、车牌号、被访居民、来访事由、签入签离时间和登记人；异常事件表包含事件时间、地点、类型、描述、处理结果和登记人；均不包含证件号。
        </p>
        <p class="export-file">下载文件名：visits_export.xlsx</p>
      </div>
      <el-button type="primary" :loading="exporting" @click="handleExport">
        一键导出
      </el-button>
    </section>

    <section class="panel">
      <div class="panel-header">
        <h3 class="panel-title">导出说明</h3>
      </div>
      <ul class="rule-list">
        <li>导出功能仅管理员可以使用。</li>
        <li>导出包含全部历史来访记录和异常事件登记，不局限于当前搜索条件；不采集、不导出来访者证件号码。</li>
        <li>后端会在 data 目录生成 visits_export.xlsx，并同步返回给浏览器下载。</li>
        <li>Excel 打开后可在工作簿底部切换“访客表”和“异常事件表”。</li>
        <li>如果浏览器没有自动开始下载，请检查是否弹出下载拦截提示。</li>
      </ul>
    </section>
  </div>
</template>

<script setup>
import { ref } from 'vue'
import { ElMessage } from 'element-plus'
import { downloadVisitsWorkbook } from '../../api'

const exporting = ref(false)

async function handleExport() {
  if (exporting.value) return
  exporting.value = true
  try {
    await downloadVisitsWorkbook()
    ElMessage.success('访客表和异常事件表已生成，正在下载 Excel 文件')
  } catch (error) {
    ElMessage.error(error.message || '导出失败')
  } finally {
    exporting.value = false
  }
}
</script>
