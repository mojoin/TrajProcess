#include "ogr_geometry.h"

// CGAL头文件
#include <CGAL/Alpha_shape_2.h>
#include <CGAL/Alpha_shape_face_base_2.h>
#include <CGAL/Alpha_shape_vertex_base_2.h>
#include <CGAL/Delaunay_triangulation_2.h>
#include <CGAL/Exact_predicates_inexact_constructions_kernel.h>
#include <CGAL/convex_hull_2.h>

#include <fstream>
#include <iostream>
#include <queue>
#include <vector>

// 定义CGAL类型
typedef CGAL::Exact_predicates_inexact_constructions_kernel K;
typedef K::FT                                               FT;
typedef K::Point_2                                          Point_2;
typedef K::Segment_2                                        Segment_2;

// 定义Alpha shape相关的类型
typedef CGAL::Alpha_shape_vertex_base_2<K>           Vb;
typedef CGAL::Alpha_shape_face_base_2<K>             Fb;
typedef CGAL::Triangulation_data_structure_2<Vb, Fb> Tds;
typedef CGAL::Delaunay_triangulation_2<K, Tds>       Triangulation_2;
typedef CGAL::Alpha_shape_2<Triangulation_2>         Alpha_shape_2;
typedef std::vector<Point_2>                         PolyLine;
typedef std::vector<Point_2>                         PolyRing;

// 三点法计算单段轨迹曲率
double CalculateCurveValue(const Point_2& p0, const Point_2& p1, const Point_2& p2)
{
	double x0 = p0.x(), y0 = p0.y();
	double x1 = p1.x(), y1 = p1.y();
	double x2 = p2.x(), y2 = p2.y();
	double dx1 = x1 - x0, dy1 = y1 - y0;
	double dx2 = x2 - x1, dy2 = y2 - y1;
	double cross = dx1 * dy2 - dy1 * dx2;
	double len1  = sqrt(dx1 * dx1 + dy1 * dy1);
	double len2  = sqrt(dx2 * dx2 + dy2 * dy2);
	if (len1 < 1e-8 || len2 < 1e-8)
		return 0.0;
	return fabs(cross) / (len1 * len2 * (len1 + len2));
}

// 计算Alpha
FT CalculateSmartAlpha(const std::vector<Point_2>& points)
{
	// 点太少直接返回安全值
	if (points.size() < 3)
		return FT(30.0);
	if (points.size() < 5)
		return FT(30.0);

	FT              avg_dist_m      = 0.0;
	double          total_curvature = 0.0;
	size_t          point_num       = points.size();
	std::vector<FT> valid_dist_list;

	for (size_t i = 0; i < point_num; ++i)
	{

		// 计算相邻点间距，用于统计四分位
		if (i < point_num - 1)
		{
			FT dx     = points[i + 1].x() - points[i].x();
			FT dy     = points[i + 1].y() - points[i].y();
			FT dist_m = CGAL::sqrt(dx * dx + dy * dy);
			if (dist_m > 1e-8)
			{
				avg_dist_m += dist_m;
				valid_dist_list.push_back(dist_m);
			}
		}

		// 局部分段计算曲率
		if (i > 0 && i < point_num - 1)
		{
			total_curvature += CalculateCurveValue(points[i - 1], points[i], points[i + 1]);
		}
	}

	size_t valid_dist_cnt = valid_dist_list.size();
	avg_dist_m /= valid_dist_cnt;
	// 全局平均曲率
	double avg_curvature = total_curvature / (point_num - 2);

	// 排序间距列表
	std::sort(valid_dist_list.begin(), valid_dist_list.end());
	size_t q1_index      = valid_dist_list.size() * 0.25;
	size_t median_index  = valid_dist_list.size() * 0.5;
	size_t q3_index      = valid_dist_list.size() * 0.75;
	FT     q1_dist_m     = valid_dist_list[q1_index];      //
	FT     median_dist_m = valid_dist_list[median_index];  //
	FT     q3_dist_m     = valid_dist_list[q3_index];      //

	double q1_dist_m_d     = (double)q1_dist_m;
	double median_dist_m_d = (double)median_dist_m;
	double q3_dist_m_d     = (double)q3_dist_m;
	double avg_dist_m_d    = (double)avg_dist_m;

	// 曲率权重
	double curvature_weight = 1.0 - (avg_curvature * 400.0);
	curvature_weight        = std::clamp(curvature_weight, 0.8, 1.0);

	// 距离融合公式
	double fuse_dist_m = (q3_dist_m_d * curvature_weight * 1.25) + (median_dist_m_d * curvature_weight * 1.15)
	                     + (avg_dist_m_d * curvature_weight * 0.9);

	// Alpha下限：22~28米
	double alpha_min = q1_dist_m_d * 30.0 + 8.0;
	alpha_min        = std::clamp(alpha_min, 22.0, 28.0);

	// Alpha上限：40~46米
	double alpha_max = (1.0 / (avg_curvature + 0.001)) * 0.012;
	alpha_max        = std::clamp(alpha_max, 40.0, 46.0);

	// 最终Alpha值计算
	FT smart_alpha = FT(fuse_dist_m * 20.0);
	smart_alpha    = std::max(smart_alpha, FT(alpha_min));
	smart_alpha    = std::min(smart_alpha, FT(alpha_max));

	return smart_alpha;
}

// 极简点相等判断：容差内一致即视为相等（覆盖所有场景）
bool IsSamePoint(const Point_2& p1, const Point_2& p2, double tolerance = 1e-6)
{
	return CGAL::to_double(CGAL::squared_distance(p1, p2)) < tolerance;
}

// ------------------- 保留必要的线段合并逻辑（仅核心部分） -------------------
int FindPointIndexInMap(const std::vector<Point_2>& point_map, const Point_2& p, double tolerance = 1e-6)
{
	for (int i = 0; i < point_map.size(); ++i)
	{
		if (IsSamePoint(point_map[i], p, tolerance))
			return i;
	}
	return -1;
}

void BuildPointToSegmentsMap(
    const std::vector<Segment_2>& segments, const std::vector<bool>& deleted, std::vector<Point_2>& point_map,
    std::unordered_map<int, std::vector<int>>& point_to_segments)
{
	point_map.clear();
	point_to_segments.clear();
	for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
	{
		if (deleted[seg_idx])
			continue;
		const auto& seg    = segments[seg_idx];
		int         p1_idx = FindPointIndexInMap(point_map, seg.source());
		if (p1_idx == -1)
		{
			p1_idx = point_map.size();
			point_map.push_back(seg.source());
		}
		int p2_idx = FindPointIndexInMap(point_map, seg.target());
		if (p2_idx == -1)
		{
			p2_idx = point_map.size();
			point_map.push_back(seg.target());
		}
		point_to_segments[p1_idx].push_back(seg_idx);
		point_to_segments[p2_idx].push_back(seg_idx);
	}
}

void RemoveOpenSegments(const std::vector<Segment_2>& segments, std::vector<bool>& deleted)
{
	deleted.assign(segments.size(), false);
	while (true)
	{
		std::vector<Point_2>                      point_map;
		std::unordered_map<int, std::vector<int>> point_to_segments;
		BuildPointToSegmentsMap(segments, deleted, point_map, point_to_segments);

		std::vector<int> connection_counts(segments.size(), 0);
		bool             has_new_open = false;
		for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
		{
			if (deleted[seg_idx])
				continue;
			const auto& seg            = segments[seg_idx];
			int         p1_idx         = FindPointIndexInMap(point_map, seg.source());
			int         p2_idx         = FindPointIndexInMap(point_map, seg.target());
			connection_counts[seg_idx] = point_to_segments[p1_idx].size() + point_to_segments[p2_idx].size() - 2;

			if (connection_counts[seg_idx] == 1)
			{
				deleted[seg_idx] = true;
				has_new_open     = true;
			}
		}
		if (!has_new_open)
			break;
	}
}

// 修复核心：双向合并线段（向后+向前，保证合并完全）
void MergeConnectedSegments(
    const std::vector<Segment_2>& segments, const std::vector<bool>& deleted, const std::vector<int>& conn_counts,
    std::vector<bool>& processed, int start_seg_idx, PolyLine& polyline)
{
	polyline.clear();
	const Segment_2& start_seg = segments[start_seg_idx];
	polyline.push_back(start_seg.source());
	polyline.push_back(start_seg.target());
	processed[start_seg_idx] = true;

	// 第一步：向后合并（从终点延伸，原有逻辑）
	Point_2 current_end = start_seg.target();
	while (true)
	{
		bool found = false;
		for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
		{
			if (deleted[seg_idx] || processed[seg_idx] || conn_counts[seg_idx] != 2)
				continue;
			const auto& seg = segments[seg_idx];
			if (IsSamePoint(current_end, seg.source()))
			{
				polyline.push_back(seg.target());
				current_end        = seg.target();
				processed[seg_idx] = true;
				found              = true;
				break;
			}
			else if (IsSamePoint(current_end, seg.target()))
			{
				polyline.push_back(seg.source());
				current_end        = seg.source();
				processed[seg_idx] = true;
				found              = true;
				break;
			}
		}
		if (!found)
			break;
	}

	// 第二步：向前合并（从起点延伸，新增核心修复逻辑）
	Point_2 current_start = start_seg.source();
	while (true)
	{
		bool found = false;
		for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
		{
			if (deleted[seg_idx] || processed[seg_idx] || conn_counts[seg_idx] != 2)
				continue;
			const auto& seg = segments[seg_idx];
			if (IsSamePoint(current_start, seg.target()))
			{
				// 向前插入到折线头部，而非追加到尾部
				polyline.insert(polyline.begin(), seg.source());
				current_start      = seg.source();
				processed[seg_idx] = true;
				found              = true;
				break;
			}
			else if (IsSamePoint(current_start, seg.source()))
			{
				polyline.insert(polyline.begin(), seg.target());
				current_start      = seg.target();
				processed[seg_idx] = true;
				found              = true;
				break;
			}
		}
		if (!found)
			break;
	}
}

// 将线段转换为线
void ConvertToPolyline(const std::vector<Segment_2>& segments, std::vector<PolyLine>& lines)
{
	lines.clear();
	if (segments.empty())
		return;
	std::vector<bool> deleted;
	RemoveOpenSegments(segments, deleted);

	// 计算连接数
	std::vector<Point_2>                      point_map;
	std::unordered_map<int, std::vector<int>> point_to_segments;
	BuildPointToSegmentsMap(segments, deleted, point_map, point_to_segments);
	std::vector<int> conn_counts(segments.size(), 0);
	for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
	{
		if (deleted[seg_idx])
			continue;
		const auto& seg      = segments[seg_idx];
		int         p1_idx   = FindPointIndexInMap(point_map, seg.source());
		int         p2_idx   = FindPointIndexInMap(point_map, seg.target());
		conn_counts[seg_idx] = point_to_segments[p1_idx].size() + point_to_segments[p2_idx].size() - 2;
	}

	// 合并/保留线段
	std::vector<bool> processed(segments.size(), false);
	for (int seg_idx = 0; seg_idx < segments.size(); ++seg_idx)
	{
		if (deleted[seg_idx] || processed[seg_idx])
			continue;

		// 合并线段的分支里增加 size 校验
		if (conn_counts[seg_idx] == 2)
		{
			PolyLine polyline;
			MergeConnectedSegments(segments, deleted, conn_counts, processed, seg_idx, polyline);
			// 新增：确保合并后的折线至少有2个点才加入结果
			if (!polyline.empty() && polyline.size() >= 2)
				lines.push_back(polyline);
		}
		else if (conn_counts[seg_idx] >= 3)  // 交叉点线段直接保留
		{
			PolyLine polyline;
			polyline.push_back(segments[seg_idx].source());
			polyline.push_back(segments[seg_idx].target());
			lines.push_back(polyline);
			processed[seg_idx] = true;
		}
	}
}

void ConstructRing(const std::vector<PolyLine>& lines, std::vector<PolyRing>& rings)
{
	rings.clear();
	if (lines.empty())
		return;

	// 第一步：准备数据，保持原始方向
	struct LineInfo
	{
		int     idx;    // 原始索引
		Point_2 start;  // 原始起点
		Point_2 end;    // 原始终点
		bool    used;
		bool    forward;  // 当前连接方向：true=正向，false=反向
	};

	std::vector<LineInfo> lineInfos;
	lineInfos.reserve(lines.size());

	for (int i = 0; i < static_cast<int>(lines.size()); ++i)
	{
		if (lines[i].size() < 2)
			continue;

		lineInfos.push_back({ i, lines[i].front(), lines[i].back(), false, true });
	}

	double tolerance = 1e-6;

	// 第二步：构建端点映射
	auto hashPoint = [tolerance](const Point_2& p)
	{
		int x = static_cast<int>(std::round(p.x() / tolerance));
		int y = static_cast<int>(std::round(p.y() / tolerance));
		return std::hash<int>()(x) ^ (std::hash<int>()(y) << 1);
	};

	auto equalPoint = [tolerance](const Point_2& a, const Point_2& b) { return IsSamePoint(a, b, tolerance); };

	std::unordered_map<Point_2, std::vector<std::pair<int, bool>>, decltype(hashPoint), decltype(equalPoint)>
	    pointToLines(10, hashPoint, equalPoint);

	for (int i = 0; i < static_cast<int>(lineInfos.size()); ++i)
	{
		// 为每个端点存储折线索引和是否在起点(true=起点, false=终点)
		pointToLines[lineInfos[i].start].push_back({ i, true });  // 在起点
		pointToLines[lineInfos[i].end].push_back({ i, false });   // 在终点
	}

	// 第三步：逐条连接线段形成环
	for (int i = 0; i < static_cast<int>(lineInfos.size()); ++i)
	{
		if (lineInfos[i].used)
			continue;

		// 尝试两种方向：从起点开始或从终点开始
		for (int direction = 0; direction < 2; direction++)
		{
			if (direction == 1 && i > 0)
				break;  // 只对第一条线尝试两个方向

			std::vector<int> ringLines;
			ringLines.push_back(i);
			lineInfos[i].used = true;

			// 根据方向确定当前环的起点和终点
			Point_2 currentStart, currentEnd;
			bool    startAtEnd = (direction == 1);

			if (startAtEnd)
			{
				// 从终点开始
				lineInfos[i].forward = false;  // 标记为反向
				currentStart         = lineInfos[i].end;
				currentEnd           = lineInfos[i].start;
			}
			else
			{
				// 从起点开始
				lineInfos[i].forward = true;  // 标记为正向
				currentStart         = lineInfos[i].start;
				currentEnd           = lineInfos[i].end;
			}

			bool progress = true;
			while (progress)
			{
				progress = false;

				// 尝试连接终点
				auto it = pointToLines.find(currentEnd);
				if (it != pointToLines.end())
				{
					for (const auto& [lineIdx, atStart] : it->second)
					{
						if (lineInfos[lineIdx].used)
							continue;

						// 确定连接方式
						bool connectForward;
						if (atStart)
						{
							// 连接到折线的起点
							connectForward = true;
						}
						else
						{
							// 连接到折线的终点
							connectForward = false;
						}

						// 记录方向并连接
						lineInfos[lineIdx].forward = connectForward;
						ringLines.push_back(lineIdx);
						lineInfos[lineIdx].used = true;

						// 更新当前终点
						if (connectForward)
						{
							currentEnd = lineInfos[lineIdx].end;
						}
						else
						{
							currentEnd = lineInfos[lineIdx].start;
						}

						progress = true;
						break;
					}
				}

				// 如果终点没有连接上，尝试连接起点
				if (!progress)
				{
					it = pointToLines.find(currentStart);
					if (it != pointToLines.end())
					{
						for (const auto& [lineIdx, atStart] : it->second)
						{
							if (lineInfos[lineIdx].used)
								continue;

							// 确定连接方式（在环的开头添加）
							bool connectForward;
							if (atStart)
							{
								// 在折线起点连接，需要反向
								connectForward = false;  // 反向添加到环开头
							}
							else
							{
								// 在折线终点连接，需要正向
								connectForward = true;  // 正向添加到环开头
							}

							// 记录方向并在环开头添加
							lineInfos[lineIdx].forward = connectForward;
							ringLines.insert(ringLines.begin(), lineIdx);
							lineInfos[lineIdx].used = true;

							// 更新当前起点
							if (connectForward)
							{
								currentStart = lineInfos[lineIdx].start;
							}
							else
							{
								currentStart = lineInfos[lineIdx].end;
							}

							progress = true;
							break;
						}
					}
				}

				// 检查环是否闭合
				if (equalPoint(currentStart, currentEnd))
				{
					break;
				}
			}

			// 如果环闭合了，构建环
			if (equalPoint(currentStart, currentEnd) && ringLines.size() >= 1)
			{
				PolyRing ring;

				// 添加第一条线
				int             firstIdx  = ringLines[0];
				const PolyLine& firstLine = lines[lineInfos[firstIdx].idx];

				if (lineInfos[firstIdx].forward)
				{
					// 正向添加
					ring.insert(ring.end(), firstLine.begin(), firstLine.end());
				}
				else
				{
					// 反向添加
					ring.insert(ring.end(), firstLine.rbegin(), firstLine.rend());
				}

				// 添加其余线段
				for (size_t j = 1; j < ringLines.size(); ++j)
				{
					int             lineIdx = ringLines[j];
					const PolyLine& line    = lines[lineInfos[lineIdx].idx];

					if (lineInfos[lineIdx].forward)
					{
						// 正向连接，跳过第一个点（避免重复）
						for (size_t k = 1; k < line.size(); ++k)
						{
							ring.push_back(line[k]);
						}
					}
					else
					{
						// 反向连接，跳过最后一个点（避免重复）
						for (int k = static_cast<int>(line.size()) - 2; k >= 0; --k)
						{
							ring.push_back(line[k]);
						}
					}
				}

				// 移除重复的起点/终点（如果有）
				if (ring.size() > 1 && equalPoint(ring.front(), ring.back()))
				{
					ring.pop_back();
				}

				// 检查环是否有效（至少3个点）
				if (ring.size() >= 3)
				{
					// 检查是否自相交（简化检查）
					bool selfIntersect = false;
					for (size_t i = 0; i < ring.size() && !selfIntersect; ++i)
					{
						for (size_t j = i + 1; j < ring.size() && !selfIntersect; ++j)
						{
							if (equalPoint(ring[i], ring[j]))
							{
								// 允许起点和终点相同
								if (!(i == 0 && j == ring.size() - 1))
								{
									selfIntersect = true;
								}
							}
						}
					}

					if (!selfIntersect)
					{
						rings.push_back(ring);
						break;  // 成功构建环，跳出方向循环
					}
				}

				// 如果构建失败，标记这些线段为未使用
				for (int lineIdx : ringLines)
				{
					lineInfos[lineIdx].used    = false;
					lineInfos[lineIdx].forward = true;  // 重置方向
				}
			}
			else
			{
				// 没有形成环，标记这些线段为未使用
				for (int lineIdx : ringLines)
				{
					lineInfos[lineIdx].used    = false;
					lineInfos[lineIdx].forward = true;  // 重置方向
				}
			}
		}
	}

	// 第四步：处理自闭合的折线
	for (int i = 0; i < static_cast<int>(lines.size()); ++i)
	{
		if (lines[i].size() < 2)
			continue;

		// 检查折线是否自闭合
		if (IsSamePoint(lines[i].front(), lines[i].back(), tolerance))
		{
			PolyRing ring = lines[i];

			// 移除重复的起点/终点
			if (ring.size() > 1 && IsSamePoint(ring.front(), ring.back(), tolerance))
			{
				ring.pop_back();
			}

			if (ring.size() >= 3)
			{
				rings.push_back(ring);
			}
		}
	}

	// 第五步：去重
	std::vector<PolyRing> uniqueRings;
	std::vector<bool>     isDuplicate(rings.size(), false);

	for (size_t i = 0; i < rings.size(); ++i)
	{
		if (isDuplicate[i])
			continue;

		for (size_t j = i + 1; j < rings.size(); ++j)
		{
			if (rings[i].size() != rings[j].size())
				continue;

			bool same = true;
			// 允许环的旋转，所以从每个可能的起点开始比较
			for (size_t startOffset = 0; startOffset < rings[i].size() && same; ++startOffset)
			{
				same = true;
				for (size_t k = 0; k < rings[i].size(); ++k)
				{
					size_t idx1 = k;
					size_t idx2 = (k + startOffset) % rings[i].size();
					if (!equalPoint(rings[i][idx1], rings[j][idx2]))
					{
						same = false;
						break;
					}
				}
				if (same)
					break;
			}

			if (same)
			{
				isDuplicate[j] = true;
			}
		}

		if (!isDuplicate[i])
		{
			uniqueRings.push_back(rings[i]);
		}
	}

	rings = std::move(uniqueRings);
}

OGRMultiPolygon* AlphaShapeToPolygon(const std::vector<Point_2>& points, bool bDegree, double alpha)
{
	if (points.size() < 3)
	{
		return nullptr;
	}

	// 正向投影近似
	auto ToMeter = [](double& x, double& y)
	{
		double lon = x;
		double lat = y;

		// 将经纬度转换为弧度
		double lonRad = lon * M_PI / 180.0;
		double latRad = lat * M_PI / 180.0;

		// 墨卡托投影
		x = lonRad * 6378137.0;  // 地球半径
		y = log(tan(M_PI / 4.0 + latRad / 2.0)) * 6378137.0;
	};
	auto ToMeterPt = [ToMeter](Point_2& pt)
	{
		double x = pt.x();
		double y = pt.y();
		ToMeter(x, y);
		pt = Point_2(x, y);
	};

	// 反向投影
	auto ToDegree = [](double& x, double& y)
	{
		double lon = x / 6378137.0 * 180.0 / M_PI;
		double lat = (2.0 * atan(exp(y / 6378137.0)) - M_PI / 2.0) * 180.0 / M_PI;

		x = lon;
		y = lat;
	};
	auto ToDegreePt = [ToDegree](Point_2& pt)
	{
		double x = pt.x();
		double y = pt.y();
		ToDegree(x, y);
		pt = Point_2(x, y);
	};

	// 保存点数据到CSV文件的函数
	auto SavePointsToCSV = [](const std::vector<Point_2>& points, const std::string& filename, int precision = 6)
	{
		// 打开文件，使用 std::ofstream::out 模式（覆盖已有文件），std::ofstream::trunc 确保清空原有内容
		std::ofstream csv_file(filename, std::ios::out | std::ios::trunc);
		if (!csv_file.is_open())
		{
			std::cerr << "错误：无法打开文件 " << filename << " 进行写入！" << std::endl;
			return false;
		}

		// 写入CSV文件头（可选，便于识别列含义）
		csv_file << "x,y" << std::endl;

		// 设置输出精度，避免浮点数显示不完整
		csv_file << std::fixed << std::setprecision(precision);

		// 遍历所有点，逐行写入x、y坐标
		for (const auto& point : points)
		{
			csv_file << point.x() << "," << point.y() << std::endl;
		}

		// 关闭文件（析构函数也会自动关闭，但显式关闭更规范）
		csv_file.close();

		std::cout << "成功：点数据已保存到 " << filename << "，共 " << points.size() << " 个点。" << std::endl;
		return true;
	};

	// 输出边界线段
	auto SaveSegmentsToCSV =
	    [bDegree, ToDegreePt](const std::vector<Segment_2>& segments, const std::string& filename, int precision = 6)
	{
		// 打开文件，使用 std::ofstream::out 模式（覆盖已有文件），std::ofstream::trunc 确保清空原有内容
		std::ofstream csv_file(filename, std::ios::out | std::ios::trunc);
		if (!csv_file.is_open())
		{
			std::cerr << "错误：无法打开文件 " << filename << " 进行写入！" << std::endl;
			return false;
		}

		// 写入CSV文件头（可选，便于识别列含义）
		csv_file << "id,wkt" << std::endl;

		// 设置输出精度，避免浮点数显示不完整
		csv_file << std::fixed << std::setprecision(precision);

		// 遍历所有点，逐行写入x、y坐标
		for (size_t i = 0; i < segments.size(); i++)
		{
			auto& seg = segments[i];

			auto s = seg.source();
			auto t = seg.target();

			if (bDegree)
			{
				ToDegreePt(s);
				ToDegreePt(t);
			}

			csv_file << i << "@ LINESTRING (" << s.x() << " " << s.y() << ", " << t.x() << " " << t.y() << ")\n"
			         << std::endl;
		}

		// 关闭文件（析构函数也会自动关闭，但显式关闭更规范）
		csv_file.close();
		return true;
	};

	// 输出边界多线
	auto SavePolylinesToCSV =
	    [bDegree, ToDegreePt](const std::vector<PolyLine>& lines, const std::string& filename, int precision = 6)
	{
		auto PolyLineToWKT = [bDegree, ToDegreePt](const PolyLine& polyline, int precision) -> std::string
		{
			if (polyline.empty())
			{
				return "";
			}

			std::ostringstream oss;
			// 设置输出精度，避免浮点数显示不完整
			oss << std::fixed << std::setprecision(precision);

			// WKT的LINESTRING格式：LINESTRING (x1 y1, x2 y2, ..., xn yn)
			oss << "LINESTRING (";

			for (size_t i = 0; i < polyline.size(); ++i)
			{
				Point_2 p = polyline[i];
				if (bDegree)
					ToDegreePt(p);

				// 转换为double类型输出，保证可读性
				double x = CGAL::to_double(p.x());
				double y = CGAL::to_double(p.y());

				oss << x << " " << y;

				// 最后一个点不加逗号
				if (i != polyline.size() - 1)
				{
					oss << ", ";
				}
			}

			oss << ")";
			return oss.str();
		};

		// 打开文件，使用 std::ofstream::out 模式（覆盖已有文件），std::ofstream::trunc 确保清空原有内容
		std::ofstream csv_file(filename, std::ios::out | std::ios::trunc);
		if (!csv_file.is_open())
		{
			std::cerr << "错误：无法打开文件 " << filename << " 进行写入！" << std::endl;
			return false;
		}

		// 写入CSV文件头（可选，便于识别列含义）
		csv_file << "id,wkt" << std::endl;

		// 设置输出精度，避免浮点数显示不完整
		csv_file << std::fixed << std::setprecision(precision);

		// 遍历所有点，逐行写入x、y坐标
		for (size_t i = 0; i < lines.size(); i++)
		{
			csv_file << i << "@ " << PolyLineToWKT(lines[i], precision) << ")\n" << std::endl;
		}

		// 关闭文件（析构函数也会自动关闭，但显式关闭更规范）
		csv_file.close();
		return true;
	};

	// 输出边界形
	auto SavePolygonsToCSV =
	    [bDegree, ToDegreePt](const std::vector<PolyRing>& rings, const std::string& filename, int precision = 6)
	{
		auto PolygonToWKT = [bDegree, ToDegreePt](const PolyRing& ring, int precision) -> std::string
		{
			if (ring.empty())
				return "";

			std::ostringstream oss;
			// 设置输出精度，避免浮点数显示不完整
			oss << std::fixed << std::setprecision(precision);
			oss << "POLYGON ((";

			for (size_t i = 0; i < ring.size(); ++i)
			{
				Point_2 p = ring[i];
				if (bDegree)
					ToDegreePt(p);

				oss << CGAL::to_double(p.x()) << " " << CGAL::to_double(p.y());
				if (i != ring.size() - 1)
					oss << ", ";
			}
			oss << "))";
			return oss.str();

			return oss.str();
		};

		// 打开文件，使用 std::ofstream::out 模式（覆盖已有文件），std::ofstream::trunc 确保清空原有内容
		std::ofstream csv_file(filename, std::ios::out | std::ios::trunc);
		if (!csv_file.is_open())
		{
			std::cerr << "错误：无法打开文件 " << filename << " 进行写入！" << std::endl;
			return false;
		}

		// 写入CSV文件头（可选，便于识别列含义）
		csv_file << "id,wkt" << std::endl;

		// 设置输出精度，避免浮点数显示不完整
		csv_file << std::fixed << std::setprecision(precision);

		// 遍历所有点，逐行写入x、y坐标
		for (size_t i = 0; i < rings.size(); i++)
		{
			csv_file << i << "@ " << PolygonToWKT(rings[i], precision) << ")\n" << std::endl;
		}

		// 关闭文件（析构函数也会自动关闭，但显式关闭更规范）
		csv_file.close();
		return true;
	};

	double dfScale   = 110000.0;  // 度转米比例系数
	double dfMinArea = 20.0;      // 面积小于20平方米
	if (bDegree)
		dfMinArea /= (dfScale * dfScale);

	try
	{
		// 1. 将OGRPoint转换为CGAL点
		std::vector<Point_2> cgalPoints;
		cgalPoints.reserve(points.size());

		for (const auto& point : points)
		{
			auto pt = point;

			// 如果需要，将经纬度转换为平面坐标
			if (bDegree)
				ToMeterPt(pt);

			cgalPoints.emplace_back(pt);
		}

		// 2. 创建Alpha shape
		Alpha_shape_2 alphaShape(cgalPoints.begin(), cgalPoints.end(), FT(10000), Alpha_shape_2::GENERAL);

		auto alpha_value = FT(alpha);
		if (alpha == 0)
		{
			// 计算最优的alpha值
			alpha_value = CalculateSmartAlpha(cgalPoints);
		}
		// 设置Alpha值
		alphaShape.set_alpha(alpha_value);

		// 4. 提取边界边
		std::vector<Segment_2> segments;
		for (auto it = alphaShape.alpha_shape_edges_begin(); it != alphaShape.alpha_shape_edges_end(); ++it)
		{
			Segment_2 seg = alphaShape.segment(*it);
			segments.push_back(seg);
		}

		// 如果没有找到边界边，返回凸包作为后备方案
		if (segments.empty())
		{
			// TODO 暂时直接返回空
			return nullptr;
		}

#ifdef OUTPUT_DEBUG_FILES
		// 输出边界线段
		SaveSegmentsToCSV(segments, "line_seg.csv");
#endif

		std::vector<PolyLine> lines;
		ConvertToPolyline(segments, lines);

#ifdef OUTPUT_DEBUG_FILES
		// 输出合并后的线段
		SavePolylinesToCSV(lines, "polyline_seg.csv");
#endif

		// 5. 将边连接成环
		std::vector<PolyRing> rings;
		ConstructRing(lines, rings);
		if (rings.empty())
		{
			return nullptr;
		}

#ifdef OUTPUT_DEBUG_FILES
		// 输出提取的环
		SavePolygonsToCSV(rings, "polygon_seg.csv");
#endif

		// 7. 创建OGR多边形
		auto ConstructOgrRing = [bDegree, ToDegree](const PolyRing& ring)
		{
			OGRLinearRing ogrRing;
			for (const auto& p : ring)
			{
				double x = CGAL::to_double(p.x());
				double y = CGAL::to_double(p.y());

				if (bDegree)
					ToDegree(x, y);

				ogrRing.addPoint(x, y);
			}
			ogrRing.closeRings();
			return ogrRing;
		};

		std::vector<OGRPolygon> vecPolygons;
		for (const auto& ring : rings)
		{
			OGRPolygon    ogrPoly;
			OGRLinearRing ogrRing = ConstructOgrRing(ring);
			ogrPoly.addRing(&ogrRing);

			// 忽略面积过小的多边形
			if (ogrPoly.get_Area() < dfMinArea)
				continue;

			vecPolygons.push_back(ogrPoly);
		}

		// 重组多边形，依次遍历多边形，找出包含关系，记录谁包含谁
		std::vector<std::pair<size_t, size_t>> vecHoles;
		for (size_t i = 0; i < vecPolygons.size(); ++i)
		{
			for (size_t j = 0; j < vecPolygons.size(); ++j)
			{
				if (i == j)
					continue;

				if (vecPolygons[i].Contains(&vecPolygons[j]))
				{
					vecHoles.push_back(std::make_pair(i, j));  // i包含j，j是孔洞
				}
			}
		}

		OGRMultiPolygon* polygon = new OGRMultiPolygon();
		for (size_t i = 0; i < vecPolygons.size(); i++)
		{
			// 从vecHoles中检查当前环是否为孔洞
			bool isHole = false;
			for (const auto& holePair : vecHoles)
			{
				if (holePair.second == i)
				{
					isHole = true;
					break;
				}
			}

			if (isHole)
				continue;

			// 如果不是孔洞，添加为主环
			OGRPolygon* mainPoly = vecPolygons[i].clone();

			// 然后查找它包含的孔洞
			for (const auto& holePair : vecHoles)
			{
				if (holePair.first == i)
				{
					// 找到一个孔洞，添加到主环中
					const auto& poly = vecPolygons[holePair.second];
					mainPoly->addRing(poly.getExteriorRing());
				}
			}

			polygon->addGeometryDirectly(mainPoly);
		}

		return polygon;
	}
	catch (const std::exception& e)
	{
		// 记录错误信息
		// 在实际应用中，这里应该记录日志
		return nullptr;
	}
}

void IntersectPoints(double p1x, double p1y, double p2x, double p2y, double step, std::vector<Point_2>& points)
{
	points.emplace_back(p1x, p1y);  // 先将第一个点加入

	// 计算两点之间距离
	double dx = p2x - p1x;
	double dy = p2y - p1y;
	double ds = hypot(dx, dy);
	if (ds < step)
		return;

	int    num   = static_cast<int>(ceil(ds / step));  // 等分的个数，需要向上取整
	double scale = 1.0 / num;
	for (int i = 1; i <= num; i++)
	{
		// 线性插值公式：p = p1 + t*(p2-p1)，t为[0,1]的比例
		double t = i * scale;
		double x = p1x + t * dx;
		double y = p1y + t * dy;
		points.emplace_back(x, y);
	}
}
