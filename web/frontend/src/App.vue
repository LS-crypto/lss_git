<template>
  <el-menu mode="horizontal" :ellipsis="false" background-color="#141e30" text-color="#e8edf5" active-text-color="#5dade2">
    <el-menu-item index="1">
      <router-link to="/">实时大屏</router-link>
    </el-menu-item>
    <el-menu-item index="2">
      <router-link to="/matches">历史比赛</router-link>
    </el-menu-item>
    <div class="nav-tip">仅展示 · 请使用硬件按键操作</div>
  </el-menu>
  <router-view />
</template>

<style scoped>
a { color: inherit; }
.nav-tip {
  margin-left: auto;
  padding: 0 20px;
  line-height: 60px;
  color: #95a5a6;
  font-size: 13px;
}
</style>
