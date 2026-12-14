<script setup lang="ts">
import { computed, onMounted, ref } from "vue";
import {
  Plane,
  ArrowDownUp,
  ArrowRight,
  Search,
  Route,
  Radio,
  MapPin,
  CheckCircle2,
  Navigation,
  Globe2,
  Clock3,
} from "@lucide/vue";
import { get, duration, type Trip, type RecordRow } from "./service";
import AirportField from "./AirportField.vue";
import RouteMap from "./RouteMap.vue";
import Lookup from "./Lookup.vue";
const tab = ref(0),
  online = ref(false),
  from = ref("HFE"),
  to = ref("SYX"),
  via = ref("CAN"),
  network = ref("hefei");
const mode = ref("plan"),
  metric = ref("time"),
  k = ref(1),
  limit = ref(0),
  error = ref(""),
  busy = ref(false);
const result = ref<Trip>(),
  stamp = ref("");
const form = computed(() => ({
  from: from.value,
  to: to.value,
  k: k.value,
  network: network.value,
  mode: mode.value,
  metric: metric.value,
  limit: limit.value,
  via: mode.value === "via" ? via.value : "",
}));
const dirty = computed(() => stamp.value !== JSON.stringify(form.value));
let request = 0;
async function submit() {
  const id = ++request;
  const state = JSON.stringify(form.value);
  busy.value = true;
  error.value = "";
  try {
    const r = await get<Trip>("route", form.value);
    if (id !== request) return;
    result.value = r;
    stamp.value = state;
    if (!r.found)
      error.value = r.excludedByCoverage
        ? "备降时间筛选排除了可行路线。试着放宽时间或增加中转。"
        : r.reachable
          ? "BFS 可达，当前中转次数或指定站条件下无解。"
          : "当前网络和备降条件下不可达。";
  } catch (e) {
    if (id === request) {
      error.value = (e as Error).message;
      result.value = undefined;
    }
  } finally {
    if (id === request) busy.value = false;
  }
}
function preset(i: number) {
  network.value = i ? "world" : "hefei";
  from.value = i === 2 ? "SFO" : "HFE";
  to.value = ["SYX", "LAX", "HNL"][i];
  mode.value = "plan";
  metric.value = "time";
  limit.value = i ? 180 : 0;
  k.value = [1, 3, 0][i];
  via.value = i ? "ICN" : "CAN";
  submit();
}
function use(a: RecordRow, side: string) {
  network.value = "world";
  if (side === "from") from.value = a.code;
  else to.value = a.code;
  k.value = 3;
  mode.value = "plan";
  limit.value = 0;
  tab.value = 0;
  submit();
}
const health = ref({ airports: 0, world: 0, candidates: 0, served: 0 });
onMounted(async () => {
  submit();
  try {
    health.value = await get("health");
    online.value = true;
  } catch {
    online.value = false;
  }
});
</script>
<template>
  <header>
    <div class="brand">
      <span><Navigation fill="currentColor" /></span>航迹
      <small>FLIGHT ROUTING</small>
    </div>
    <nav>
      <button
        v-for="(name, i) in ['航线规划', '机场目录', '航班查询']"
        :class="{ active: tab === i }"
        @click="tab = i"
      >
        <component :is="[Route, Globe2, Radio][i]" />{{ name }}
      </button>
    </nav>
    <div class="connection">
      <i :class="{ offline: !online }"></i>{{ online ? "服务在线" : "连接中"
      }}<b>v1.1</b>
    </div>
  </header>
  <main>
    <section class="workspace" v-show="tab === 0">
      <aside class="panel">
        <div class="eyebrow">ROUTE PLANNER</div>
        <h1>规划航线</h1>
        <div class="toggle">
          <button :class="{ active: network === 'hefei' }" @click="preset(0)">
            合肥演示</button
          ><button :class="{ active: network === 'world' }" @click="preset(1)">
            全球航线
          </button>
        </div>
        <form @submit.prevent="submit">
          <div class="points">
            <AirportField v-model="from" label="出发机场" />
            <button
              class="swap"
              type="button"
              title="交换起终点"
              @click="[from, to] = [to, from]"
            >
              <ArrowDownUp />
            </button>
            <AirportField v-model="to" label="到达机场" />
          </div>
          <div class="pair">
            <label
              >规划方式<select v-model="mode">
                <option value="plan">最优路线</option>
                <option value="recommend">推荐中转</option>
                <option value="via">指定中转</option>
              </select></label
            >
            <label
              >最多中转<select v-model.number="k">
                <option v-for="i in 9" :value="i - 1">
                  {{ i === 1 ? "仅直飞" : i - 1 + " 次" }}
                </option>
              </select></label
            >
          </div>
          <AirportField v-if="mode === 'via'" v-model="via" label="必经机场" />
          <div class="pair">
            <label
              >优化目标<select v-model="metric">
                <option value="time">飞行时间最短</option>
                <option value="km">飞行距离最短</option>
              </select></label
            >
            <label
              >备降时间模拟<select v-model.number="limit">
                <option :value="0">不限制</option>
                <option v-for="n in [60, 120, 180, 240]" :value="n">
                  {{ n }} 分钟
                </option>
              </select></label
            >
          </div>
          <button class="primary" :disabled="busy">
            <Search />{{ busy ? "计算中…" : "查询航线" }}
          </button>
        </form>
        <div v-if="error" class="notice" role="alert">{{ error }}</div>
        <div v-else-if="dirty" class="notice">
          条件已更改，点击查询刷新结果。
        </div>
        <div class="examples">
          <b>快速示例</b
          ><button
            v-for="(s, i) in [
              '合肥 → 三亚',
              '合肥 → 洛杉矶',
              '旧金山 → 檀香山',
            ]"
            @click="preset(i)"
          >
            {{ s }}<ArrowRight />
          </button>
        </div>
      </aside>
      <div class="right" v-if="result?.found">
        <div class="chart panel">
          <div class="resulttop">
            <div>
              <small
                >{{
                  result.network === "hefei" ? "模拟航班" : "历史网络 · 2014"
                }}
                · {{ result.stops ? result.stops + " 次中转" : "直飞" }}</small
              >
              <h2>
                {{ result.legs[0].from.code }} <ArrowRight />
                {{ result.legs.at(-1)?.to.code }}
              </h2>
            </div>
            <div class="stats">
              <div>
                <small>总航程</small
                ><strong>{{ result.km.toLocaleString() }} <em>km</em></strong>
              </div>
              <div>
                <small>空中时间</small
                ><strong>{{ duration(result.minutes) }}</strong>
              </div>
            </div>
          </div>
          <RouteMap :trip="result" />
        </div>
        <section class="panel legs">
          <div class="legtitle">
            <h3>航段明细</h3>
            <span><CheckCircle2 /> BFS 可达</span
            ><small>分层 Bellman–Ford</small>
          </div>
          <div v-for="(l, i) in result.legs" class="leg">
            <b>{{ i + 1 }}</b>
            <div class="station">
              <strong>{{ l.from.name }}</strong
              ><small>{{ l.from.code }}</small>
            </div>
            <span class="path"><Plane />{{ l.id }}</span>
            <div class="station">
              <strong>{{ l.to.name }}</strong
              ><small>{{ l.to.code }}</small>
            </div>
            <small>{{ l.km.toLocaleString() }} km</small
            ><small>{{ duration(l.minutes) }}</small>
          </div>
          <details :open="!!result.etops">
            <summary>
              地球曲率与 ETOPS 教学估算 ·
              {{ result.etops ? result.etops + " 分钟" : "未筛选" }}
            </summary>
            <p>
              两端大圆距离
              {{ result.directKm.toLocaleString() }} km。沿每段大圆每隔至多 80
              km 采样，按假设速度 720 km/h 估算至起降点或
              {{
                health.candidates
              }}
              座有定期服务的大型机场中最近一座的时间。用保守上界筛边后再规划。
            </p>
            <p v-for="l in result.legs">
              <b>{{ l.id }}</b> · 最远采样点附近 {{ l.nearest.code }}，估算
              {{ l.peak }} 分钟，上界 {{ l.bound }} 分钟。
            </p>
            <p>
              候选机场仅按地理位置选择，备降点不计入旅客中转。未核实运行批准、机场适用性等条件，不能用于实际放行或导航。
            </p>
          </details>
        </section>
      </div>
      <div v-else class="panel empty">
        <Globe2 />
        <h2>{{ busy ? "正在规划" : "没有匹配的路线" }}</h2>
        <p>{{ error }}</p>
        <button class="primary" @click="preset(0)">恢复合肥示例</button>
      </div>
    </section>
    <Lookup
      v-if="tab !== 0"
      :key="tab"
      :directory="tab === 1"
      :health="health"
      @pick="use"
    />
    <footer>
      机场目录 {{ health.airports.toLocaleString() }} · 历史航线
      {{ health.world.toLocaleString() }}　<span
        >飞行时间不含候机，仅供教学演示。</span
      ><a href="/data/SOURCES.md" target="_blank">数据来源</a
      ><a href="/data/flight.sqlite" download>下载 SQLite</a>
    </footer>
  </main>
</template>
