// SPDX-License-Identifier: GPL-2.0+
/* Import LK's runtime RAM description without changing its source tree. */
#include <linux/errno.h>
#include <linux/libfdt.h>
#include <linux/string.h>
#include "firmware.h"

static u64 read_64(const fdt32_t *cells)
{
	return ((u64)fdt32_ld(cells) << 32) | fdt32_ld(cells + 1);
}

static int check_firmware(const void *blob)
{
	int ret;

	ret = fdt_check_header(blob);
	if (ret)
		return ret;
	if (fdt_totalsize(blob) > MT6877_FDT_MAX_SIZE)
		return -E2BIG;
	ret = fdt_check_full(blob, fdt_totalsize(blob));
	if (ret)
		return ret;
	if (fdt_address_cells(blob, 0) != 2 || fdt_size_cells(blob, 0) != 2)
		return -EINVAL;
	return 0;
}

static int add_reservation(void *blob, u64 address, u64 size)
{
	u64 start, length, end;
	int i, ret;

	if (!size)
		return 0;
	end = address + size;
	if (end < address)
		return -EOVERFLOW;
	if (address < 0x44000000 && end > 0x40000000)
		return -EINVAL;
	/* Coalesce duplicate/overlapping ranges, including the source FDT. */
	for (i = 0; i < fdt_num_mem_rsv(blob); ) {
		ret = fdt_get_mem_rsv(blob, i, &start, &length);
		if (ret)
			return ret;
		if (start + length < start)
			return -EOVERFLOW;
		if (address <= start + length && start <= end) {
			if (start < address)
				address = start;
			if (start + length > end)
				end = start + length;
			ret = fdt_del_mem_rsv(blob, i);
			if (ret)
				return ret;
			i = 0;
		} else {
			i++;
		}
	}
	return fdt_add_mem_rsv(blob, address, end - address);
}

int mt6877_lk_reserve(void *control, const void *firmware, u64 address)
{
	const fdt32_t *reg;
	u64 start, size;
	int i, length, parent, node, ret;

	ret = check_firmware(firmware);
	if (ret)
		return ret;
	for (i = 0; i < fdt_num_mem_rsv(firmware); i++) {
		ret = fdt_get_mem_rsv(firmware, i, &start, &size);
		if (ret)
			return ret;
		ret = add_reservation(control, start, size);
		if (ret)
			return ret;
	}
	parent = fdt_path_offset(firmware, "/reserved-memory");
	if (parent < 0 && parent != -FDT_ERR_NOTFOUND)
		return parent;
	if (parent >= 0) {
		if (fdt_address_cells(firmware, parent) != 2 ||
		    fdt_size_cells(firmware, parent) != 2)
			return -EINVAL;
		reg = fdt_getprop(firmware, parent, "ranges", &length);
		if (reg && length)
			return -EOPNOTSUPP;
		fdt_for_each_subnode(node, firmware, parent) {
			reg = fdt_getprop(firmware, node, "reg", &length);
			if (!reg) {
				if (length != -FDT_ERR_NOTFOUND)
					return length;
				/* Size-only dynamic pools have no fixed allocation. */
				continue;
			}
			if (length <= 0 || length % (4 * sizeof(*reg)))
				return -EINVAL;
			for (i = 0; i < length / (int)sizeof(*reg); i += 4) {
				ret = add_reservation(control, read_64(reg + i),
						      read_64(reg + i + 2));
				if (ret)
					return ret;
			}
		}
	}
	return add_reservation(control, address, fdt_totalsize(firmware));
}

int mt6877_lk_import(void *control, const void *firmware, u64 address)
{
	fdt32_t banks[MT6877_MAX_BANKS * 4];
	const fdt32_t *reg;
	const char *status;
	u64 start, size, other, other_size;
	int node = -1, memory, count = 0, length, i, j, ret;
	bool arena = false;

	ret = check_firmware(firmware);
	if (ret)
		return ret;
	/* A static control-tree bank must not survive beside runtime banks. */
	ret = fdt_node_offset_by_prop_value(control, -1, "device_type", "memory", 7);
	if (ret >= 0)
		return -EEXIST;
	if (ret != -FDT_ERR_NOTFOUND)
		return ret;
	while (true) {
		node = fdt_node_offset_by_prop_value(firmware, node,
						     "device_type", "memory", 7);
		if (node == -FDT_ERR_NOTFOUND)
			break;
		if (node < 0)
			return node;
		status = fdt_getprop(firmware, node, "status", &length);
		if (status) {
			if (length <= 0 || status[length - 1])
				return -EINVAL;
			if (!((length == 5 && !memcmp(status, "okay", 5)) ||
			      (length == 3 && !memcmp(status, "ok", 3))))
				continue;
		}
		reg = fdt_getprop(firmware, node, "reg", &length);
		if (!reg || length <= 0 || length % (4 * sizeof(*reg)))
			return -EINVAL;
		for (i = 0; i < length / (int)sizeof(*reg); i += 4) {
			start = read_64(reg + i);
			size = read_64(reg + i + 2);
			if (!size || start < 0x40000000 || start + size < start)
				return -EINVAL;
			if (count == MT6877_MAX_BANKS)
				return -E2BIG;
			for (j = 0; j < count; j++) {
				other = read_64(banks + j * 4);
				other_size = read_64(banks + j * 4 + 2);
				if (start < other + other_size && other < start + size)
					return -EINVAL;
			}
			if (start == 0x40000000 && size >= 0x4000000)
				arena = true;
			memcpy(banks + count * 4, reg + i, 4 * sizeof(*reg));
			count++;
		}
	}
	if (!count)
		return -ENODEV;
	if (!arena)
		return -ERANGE;
	memory = fdt_add_subnode(control, 0, "memory");
	if (memory < 0)
		return memory;
	ret = fdt_setprop_string(control, memory, "device_type", "memory");
	if (ret)
		return ret;
	ret = fdt_setprop(control, memory, "reg", banks, count * 4 * sizeof(*banks));
	if (ret)
		return ret;
	return mt6877_lk_reserve(control, firmware, address);
}
