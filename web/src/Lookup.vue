<script setup lang="ts">
import { ref, onMounted } from "vue";
import { Search } from "@lucide/vue";
import { get, airports, type RecordRow } from "./service";
const props = defineProps<{
  directory: boolean;
  health: { airports: number; served: number };
}>();
defineEmits<{ pick: [a: RecordRow, side: string] }>();
const q = ref(props.directory ? "合肥" : "HFE"),
  mode = ref("area"),
  date = ref(new Date().toISOString().slice(0, 10)),
  elapsed = ref(45);
const rows = ref<RecordRow[]>([]),
  info = ref<any>(),
  loading = ref(false),
  error = ref(""),
  searched = ref(false);
const kinds: Record<string, string> = {
  area: "机场周边",
  callsign: "呼号",
  reg: "注册号",
  icao: "ICAO24 地址",
  simulation: "航段模拟",
  status: "航司状态",
};
const samples: Record<string, string> = {
  area: "HFE",
  callsign: "CCA981",
  reg: "B-1234",
  icao: "780ABC",
  simulation: "HF104",
  status: "LH200",
};
let seq = 0;
function clear() {
  seq++;
  q.value = samples[mode.value];
  error.value = "";
  info.value = null;
  searched.value = false;
  loading.value = false;
}
async function replay() {
  const n = ++seq;
  loading.value = false;
  error.value = "";
  info.value = null;
  try {
    const response = await fetch("/hefei-observation.json");
    const snapshot = await response.json();
    if (n === seq) info.value = snapshot;
  } catch {
    if (n === seq) error.value = "快照文件读取失败";
  }
}
async function run() {
  const n = ++seq;
  loading.value = true;
  error.value = "";
  info.value = null;
  rows.value = [];
  searched.value = false;
  const value = q.value.trim().toUpperCase();
  try {
    if (props.directory) rows.value = await airports(q.value.trim());
    else {
      const r =
        mode.value === "simulation"
          ? await get("simulation", { id: value, elapsed: elapsed.value })
          : mode.value === "status"
            ? await get("status", { number: value, date: date.value })
            : await get("positions", { kind: mode.value, value });
      if (n === seq) info.value = r;
    }
  } catch (e) {
    if (n === seq) error.value = (e as Error).message;
  } finally {
    if (n === seq) {
      loading.value = false;
      searched.value = true;
    }
  }
}
onMounted(() => {
  if (props.directory) run();
});
</script>
<template>
  <section class="panel library">
    <div class="form-title">
      <h2>{{ directory ? "检索机场" : "查询动态" }}</h2>
      <small>{{ directory ? "IATA  /  ICAO" : "ADS-B  /  SIMULATION" }}</small>
    </div>
    <p v-if="directory">
      按三字码、四字码、城市或机场名检索。目录收录
      {{ health.airports }} 座机场，其中
      {{ health.served }} 座参与历史网络。部分机场支持中文。
    </p>
    <p v-else>
      ADS-B 展示接收站观测，机场周边半径 60
      海里。未接收到信号无法推断航班取消。模拟航段和航司状态单独查询。
    </p>
    <form class="lookup" @submit.prevent="run">
      <select
        v-if="!directory"
        v-model="mode"
        @change="clear"
        aria-label="查询类型"
      >
        <option v-for="(title, key) in kinds" :value="key">{{ title }}</option>
      </select>
      <input
        v-model="q"
        aria-label="查询内容"
        maxlength="60"
        required
        :placeholder="directory ? '合肥 / SFO / ZSOF' : samples[mode]"
      />
      <input
        type="date"
        v-if="mode === 'status'"
        v-model="date"
        aria-label="出发日期"
        required
      />
      <label v-if="mode === 'simulation'"
        >起飞后分钟<input
          type="number"
          min="0"
          max="100000"
          v-model.number="elapsed"
          required
      /></label>
      <button class="primary" :disabled="loading">
        <Search />{{ loading ? "查询中" : "查询" }}
      </button>
    </form>
    <button v-if="!directory" @click="replay" class="snapshot">
      回放合肥离线快照
    </button>
    <p v-if="mode === 'status'">
      按起飞地日期调用 Lufthansa
      航班状态接口，需要服务器端访问令牌，覆盖范围取决于授权。
    </p>
    <p v-if="mode === 'simulation'">
      使用演示编号 HF104 或历史航段编号
      HFEICN。沿球面大圆按时间插值，不代表实际航迹。
    </p>
    <div class="notice" v-if="error" role="alert">{{ error }}</div>
    <template v-else-if="directory">
      <div v-for="a in rows" class="airrow">
        <b>{{ a.code }}</b>
        <div>
          <strong>{{ a.name }}</strong><small
            >{{ a.icao }} · {{ a.city }} / {{ a.country }} ·
            {{ a.lat.toFixed(3) }}, {{ a.lon.toFixed(3) }} ·
            {{ a.outbound }} 条历史出边</small
          >
        </div>
        <button @click="$emit('pick', a, 'from')">设为起点</button
        ><button @click="$emit('pick', a, 'to')">设为终点</button>
      </div>
      <p v-if="searched && !rows.length">
        未找到机场，请尝试三字码或英文名称。
      </p>
    </template>
    <template v-else-if="info">
      <div v-if="info.source === 'simulation'" class="airrow">
        <b>{{ info.id }}</b>
        <div>
          <strong
            >{{ info.from.name }} → {{ info.to.name }} ·
            {{
              info.state === "arrived"
                ? "已抵达"
                : info.state === "departing"
                  ? "起飞"
                  : "模拟飞行中"
            }}</strong
          ><small
            >{{ info.elapsed }} / {{ info.minutes }} 分钟 ·
            {{ info.lat.toFixed(3) }}, {{ info.lon.toFixed(3) }}</small
          >
        </div>
      </div>
      <template v-else-if="info.source === 'Lufthansa'"
        ><p v-for="f in info.items">
          {{ f.Departure?.AirportCode }} → {{ f.Arrival?.AirportCode }} ·
          {{ f.FlightStatus?.Definition || f.FlightStatus?.Code || "状态未知" }}
        </p></template
      >
      <template v-else
        ><p>
          <strong v-if="info.recorded">合肥历史回放 · 非实时 · </strong>
          adsb.lol ·
          {{ info.recorded ? "离线快照" : info.cached ? "缓存" : "上游快照" }} ·
          {{ new Date(info.observedAtMs).toLocaleString() }} ·
          {{ info.items.length }} 条观测
        </p>
        <p v-if="!info.items.length">
          该条件下暂无观测，请检查范围或稍后再试。
        </p>
        <div class="airrow" v-for="f in info.items">
          <b>{{ f.number }}</b>
          <div>
            <strong
              >{{ f.registration || "注册号未知" }} ·
              {{ f.model || "机型未知" }}</strong
            ><small
              >{{ f.id }} · {{ f.lat ?? "—" }}, {{ f.lon ?? "—" }} · 位置年龄
              {{ f.ageSeconds ?? "—" }} s</small
            >
          </div>
          <span>{{
            f.altitudeFt === "ground" ? "地面" : (f.altitudeFt ?? "—") + " ft"
          }}</span><span>{{ f.speedKt ?? "—" }} kt</span>
        </div></template
      ></template
    >
  </section>
</template>
