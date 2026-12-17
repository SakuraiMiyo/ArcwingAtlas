<script setup lang="ts">
import { Route, Globe2, Radio } from "@lucide/vue";
const tab = defineModel<number>({ required: true });
defineProps<{ online: boolean | null }>();
const pages = [
  {
    name: "航线规划",
    title: "飞机航线规划系统",
    section: "数据结构课程设计　/　选题 10",
    icon: Route,
  },
  {
    name: "机场目录",
    title: "全球机场目录",
    section: "02　/　AIRPORT DIRECTORY",
    icon: Globe2,
  },
  {
    name: "航班查询",
    title: "航班查询",
    section: "03　/　FLIGHT LOOKUP",
    icon: Radio,
  },
];
</script>
<template>
  <header class="mast">
    <div class="mast-inner">
      <div class="topline">
        <div class="brand">
          <svg viewBox="0 0 56 32" aria-hidden="true">
            <path
              fill="currentColor"
              d="M0 31 26 1h9L9 31zm14 0L40 1h10L24 31zm15 0L46 12l9 19H44l-2-6-4 6Z"
            /></svg
          >航路 010
        </div>
        <nav aria-label="查询功能">
          <button
            v-for="(p, i) in pages"
            :key="p.name"
            :aria-current="tab === i ? 'page' : undefined"
            @click="tab = i"
          >
            <component :is="p.icon" />{{ p.name }}
          </button>
        </nav>
        <div class="connection">
          <i :class="{ offline: !online }"></i
          >{{ online ? "服务在线" : online === false ? "服务离线" : "连接中"
          }}<b> C++20</b>
        </div>
      </div>
      <div class="cover">
        <div class="copy" :key="tab">
          <div class="eyebrow">{{ pages[tab].section }}</div>
          <h1>{{ pages[tab].title }}</h1>
        </div>
        <div class="art" aria-hidden="true">
          <div class="watermark">779</div>
          <svg
            viewBox="0 0 760 300"
            class="contrail"
            fill="none"
            stroke="currentColor"
          >
            <circle cx="430" cy="150" r="232" />
            <circle
              cx="430"
              cy="150"
              r="210"
              stroke-dasharray="1.4 11"
              stroke-width="9"
            />
            <path
              d="M-440 370Q190 338 1010 -80M95 425Q226 76 1143 -64"
              stroke-width="2"
              stroke-dasharray="8 11"
            />
          </svg>
          <img
            src="/airroute-779.webp"
            alt=""
            width="1520"
            height="600"
            fetchpriority="high"
          />
        </div>
        <div class="type" aria-hidden="true">777-9　/　GE9X × 2</div>
      </div>
    </div>
  </header>
</template>
