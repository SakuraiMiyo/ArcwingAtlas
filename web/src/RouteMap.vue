<script setup lang="ts">
import { ref, computed, onMounted, onUnmounted, watch } from "vue";
import { geoMercator, geoPath, geoGraticule, geoInterpolate } from "d3-geo";
import { feature } from "topojson-client";
import type { Topology } from "topojson-specification";
import land from "world-atlas/land-50m.json";
import { Plus, Minus, LocateFixed, Play, Pause, RotateCcw } from "@lucide/vue";
import { type Trip, type Point } from "./service";
const props = defineProps<{ trip: Trip }>();
const earth = feature(
  land as unknown as Topology,
  (land as unknown as Topology).objects.land,
);
const box = ref<HTMLElement>(),
  w = ref(840),
  h = ref(480);
const zoom = ref(1),
  offset = ref<Point>([0, 0]);
let drag: Point | null = null,
  observer: ResizeObserver;
const legs = computed(() => props.trip.legs);
const nodes = computed(() => [
  legs.value[0].from,
  ...legs.value.map((l) => l.to),
]);
const tracks = computed(() => legs.value.flatMap((l) => l.track));
const worst = computed(() =>
  legs.value.reduce((l, r) => (l.bound > r.bound ? l : r)),
);
const marker = computed(() => world.value.projection(worst.value.critical)!);
const world = computed(() => {
  // Put the map seam in the largest unused longitude gap, including Pacific routes.
  const lons = tracks.value.map((p) => p[0]).sort((a, b) => a - b);
  let gap = -1,
    center = 0;
  lons.forEach((x, i) => {
    const delta = (lons[i + 1] ?? lons[0] + 360) - x;
    if (delta > gap) {
      gap = delta;
      center = x + gap / 2 - 180;
    }
  });
  const projection = geoMercator()
    .rotate([-center, 0])
    .translate([0, 0])
    .scale(1);
  const pts = tracks.value.map((p) => projection(p)!);
  const xx = pts.map((p) => p[0]),
    yy = pts.map((p) => p[1]);
  const mx = Math.max(...xx),
    nx = Math.min(...xx),
    my = Math.max(...yy),
    ny = Math.min(...yy);
  const scale =
    Math.min(
      (w.value - (w.value < 500 ? 108 : 212)) / (mx - nx || 0.00001),
      (h.value - 143) / (my - ny || 0.00001),
      8500,
    ) * zoom.value;
  projection
    .scale(scale)
    .translate([
      w.value / 2 - ((mx + nx) * scale) / 2 + offset.value[0],
      h.value / 2 + 6 - ((my + ny) * scale) / 2 + offset.value[1],
    ]);
  projection.clipExtent([
    [0, 0],
    [w.value, h.value],
  ]);
  const path = geoPath(projection);
  const grid = geoGraticule().step(scale > 900 ? [3, 3] : [15, 15])();
  const cities = [
    ["武汉", 114.3, 30.58],
    ["上海", 121.47, 31.23],
    ["长沙", 112.94, 28.22],
    ["南昌", 115.86, 28.68],
    ["福州", 119.3, 26.08],
    ["南宁", 108.3, 22.82],
    ["贵阳", 106.63, 26.65],
    ["重庆", 106.55, 29.56],
    ["昆明", 102.71, 25.04],
    ["杭州", 120.15, 30.28],
    ["郑州", 113.62, 34.75],
    ["台北", 121.56, 25.04],
    ["河内", 105.85, 21.03],
    ["马尼拉", 120.98, 14.6],
    ["北京", 116.39, 39.9],
    ["成都", 104.06, 30.57],
  ] as const;
  const points = nodes.value.map((n) => projection([n.lon, n.lat])!);
  return {
    projection,
    land: path(earth),
    grid: path(grid),
    points,
    cities:
      scale > 740
        ? cities
            .map(([name, x, y]) => ({ name, p: projection([x, y])! }))
            .filter((c) =>
              points.every(
                (p) => Math.hypot(p[0] - c.p[0], p[1] - c.p[1]) > 95,
              ),
            )
        : [],
    lines: legs.value.map(
      (l) => path({ type: "LineString", coordinates: l.track }) || "",
    ),
  };
});
const elapsed = ref(0),
  playing = ref(false);
let timer = 0;
function reset() {
  zoom.value = 1;
  offset.value = [0, 0];
}
function begin(e: PointerEvent) {
  drag = [e.clientX - offset.value[0], e.clientY - offset.value[1]];
  (e.currentTarget as SVGElement).setPointerCapture(e.pointerId);
}
function move(e: PointerEvent) {
  if (drag) offset.value = [e.clientX - drag[0], e.clientY - drag[1]];
}
watch(
  () => props.trip,
  () => {
    reset();
    playing.value = false;
    elapsed.value = 0;
  },
);
onMounted(() => {
  observer = new ResizeObserver(([e]) => {
    w.value = Math.max(250, e.contentRect.width);
    h.value = Math.max(230, e.contentRect.height);
  });
  observer.observe(box.value!);
  timer = window.setInterval(() => {
    if (!playing.value) return;
    elapsed.value = Math.min(
      props.trip.minutes,
      elapsed.value + props.trip.minutes / 500,
    );
    if (elapsed.value >= props.trip.minutes) playing.value = false;
  }, 40);
});
onUnmounted(() => {
  observer.disconnect();
  clearInterval(timer);
});
const aircraft = computed(() => {
  let t = elapsed.value;
  for (const leg of legs.value) {
    if (t <= leg.minutes || leg === legs.value.at(-1)) {
      const f = geoInterpolate(leg.track[0], leg.track[100]),
        r = t / leg.minutes;
      const p = world.value.projection(f(r))!,
        next = world.value.projection(f(r + 0.001))!;
      return {
        p,
        angle:
          (Math.atan2(next[1] - p[1], next[0] - p[0]) * 180) / Math.PI + 90,
        id: leg.id,
      };
    }
    t -= leg.minutes;
  }
  return null;
});
function play() {
  if (elapsed.value >= props.trip.minutes) elapsed.value = 0;
  playing.value = !playing.value;
}
</script>
<template>
  <div class="mapbox" ref="box">
    <svg
      class="map"
      :viewBox="'0 0 ' + w + ' ' + h"
      role="img"
      aria-label="可拖动的大圆航迹示意图"
      @pointerdown="begin"
      @pointermove="move"
      @lostpointercapture="drag = null"
    >
      <defs>
        <linearGradient id="terrain" x1="0" x2="1" y1="0" y2="1">
          <stop stop-color="#1b447d" />
          <stop offset="1" stop-color="#122f5e" />
        </linearGradient>
      </defs>
      <path
        :d="world.land || ''"
        fill="url(#terrain)"
        stroke="#4373a9"
        stroke-width="1.15"
      />
      <path
        :d="world.grid || ''"
        fill="none"
        stroke="#badfff"
        stroke-opacity=".13"
        stroke-dasharray="2 4"
      />
      <g
        v-for="c in world.cities"
        :transform="'translate(' + c.p + ')'"
        fill="#acc8ec"
      >
        <circle r="2" />
        <text x="7" y="4" font-size="11">{{ c.name }}</text>
      </g>
      <g v-for="(line, i) in world.lines" :key="i" fill="none">
        <path
          :d="line"
          stroke="#57b7ff"
          stroke-opacity=".13"
          stroke-width="10"
        />
        <path
          :d="line"
          class="course-line"
          pathLength="1"
          stroke="#7edaff"
          stroke-width="3"
          stroke-linecap="round"
        />
      </g>
      <g v-if="trip.etops" :transform="'translate(' + marker + ')'">
        <circle r="8" stroke="#ffe59b" stroke-width="1.5" fill="#0c2536" />
        <path d="M0 -4 L4 0 L0 4 L-4 0Z" fill="#ff865e" />
        <title>
          限制最紧航段 {{ worst.id }} · 最近候选 {{ worst.nearest.code }}
        </title>
      </g>
      <g
        v-for="(n, i) in nodes"
        :key="i"
        :transform="'translate(' + world.points[i] + ')'"
      >
        <circle r="13" fill="#82c9ff" opacity=".19" />
        <circle
          r="6"
          fill="#174ada"
          :stroke="i && i < nodes.length - 1 ? '#ff7949' : '#fff'"
          stroke-width="3"
        />
        <g
          :transform="
            'translate(' +
            (world.points[i][0] > w - 96 ? -46 : -9) +
            ',' +
            (i % 2 ? -26 : 36) +
            ')'
          "
        >
          <rect
            x="-5"
            y="-16"
            width="56"
            height="26"
            rx="3"
            fill="#164bd9"
            opacity=".91"
          />
          <text
            x="23"
            y="2"
            font-size="14"
            text-anchor="middle"
            font-weight="750"
            fill="white"
            letter-spacing="1"
          >
            {{ n.code }}
          </text>
        </g>
      </g>
      <g
        v-if="aircraft"
        :transform="
          'translate(' + aircraft.p + ') rotate(' + aircraft.angle + ')'
        "
      >
        <path
          d="M0 -17 Q3 -17 3 -5 L15 3 L15 6 L3 3 L2 12 L7 15 L7 17 L0 15 L-7 17 L-7 15 L-2 12 L-3 3 L-15 6 L-15 3 L-3 -5 Q-3 -17 0 -17"
          fill="#fff"
          stroke="#081f4a"
          stroke-width="1.2"
        />
      </g>
    </svg>
    <div class="legend">
      <i></i> 大圆航迹 <b>·</b>
      {{ trip.network === "hefei" ? "合肥演示" : "历史航线" }}
      <span v-if="trip.etops" style="color: #ffda89"
        >◆ 备降上界 {{ worst.bound }} 分</span
      >
    </div>
    <div class="tools">
      <button title="放大" @click="zoom = Math.min(zoom * 1.35, 5)">
        <Plus /></button
      ><button title="缩小" @click="zoom = Math.max(zoom / 1.35, 0.22)">
        <Minus /></button
      ><button title="复位" @click="reset"><LocateFixed /></button>
    </div>
    <small class="credit">Natural Earth · 航迹示意</small>
  </div>
  <div class="player">
    <button :title="playing ? '暂停' : '播放模拟'" @click="play">
      <Pause v-if="playing" /><Play v-else fill="currentColor" />
    </button>
    <div>
      <strong>航迹模拟</strong
      ><small
        >{{ aircraft?.id }} ·
        {{
          elapsed >= trip.minutes
            ? "已抵达"
            : playing
              ? "飞行中"
              : elapsed
                ? "已暂停"
                : "待起飞"
        }}</small
      >
    </div>
    <input
      aria-label="模拟进度"
      type="range"
      :style="{ '--progress': (elapsed / trip.minutes) * 100 + '%' }"
      min="0"
      step=".01"
      :max="trip.minutes"
      v-model.number="elapsed"
    />
    <small>{{ Math.floor(elapsed) }} / {{ trip.minutes }} min</small>
    <button
      title="从头开始"
      @click="
        elapsed = 0;
        playing = false;
      "
    >
      <RotateCcw />
    </button>
  </div>
</template>
