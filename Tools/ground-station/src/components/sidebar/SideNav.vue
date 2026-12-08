<script setup lang="ts">
import { useRoute } from 'vue-router'
import { Monitor, ChatLineSquare, Setting, Connection, InfoFilled } from '@element-plus/icons-vue'

const route = useRoute()
</script>

<template>
  <el-menu
    :default-active="route.path"
    :collapse="true"
    router
    popper-class="side-nav-popup"
    class="side-nav"
  >
    <el-menu-item index="/">
      <el-icon><Monitor /></el-icon>
      <template #title>操控台</template>
    </el-menu-item>
    <el-menu-item index="/messages">
      <el-icon><ChatLineSquare /></el-icon>
      <template #title>运行记录</template>
    </el-menu-item>
    <el-sub-menu index="/settings">
      <template #title>
        <el-icon><Setting /></el-icon>
        <span>系统设置</span>
      </template>
      <el-menu-item index="/settings/comm">
        <el-icon><Connection /></el-icon>
        <template #title>连接</template>
      </el-menu-item>
      <el-menu-item index="/settings/about">
        <el-icon><InfoFilled /></el-icon>
        <template #title>关于</template>
      </el-menu-item>
    </el-sub-menu>
  </el-menu>
</template>

<style scoped lang="scss">
@use '../../styles/variables' as *;

.side-nav {
  width: $sidebar-width-collapsed;
  height: 100%;
  background: var(--color-sidebar);
  border-right: 1px solid var(--border-color);
  flex-shrink: 0;
  padding: 8px 0;
}
</style>

<style lang="scss">
.side-nav.el-menu {
  --el-menu-bg-color: transparent;
  --el-menu-text-color: var(--text-primary);
  --el-menu-active-color: var(--color-sidebar-active-text);
  --el-menu-hover-bg-color: transparent;
  border-right: none;

  > .el-menu-item,
  > .el-sub-menu > .el-sub-menu__title {
    height: 40px;
    line-height: 40px;
    margin: 2px 8px;
    border-radius: 8px;
    &:hover { background: var(--hover-bg) !important; }
  }

  > .el-menu-item.is-active,
  > .el-sub-menu.is-active > .el-sub-menu__title {
    background: var(--color-sidebar-active) !important;
    color: var(--color-sidebar-active-text);
  }
}

.side-nav-popup.el-menu--popup {
  background: var(--color-sidebar) !important;
  border: 1px solid var(--border-color) !important;
}
</style>
