
#include "util/format/u_format.h"
#include "compiler/nir/nir_builder.h"
#include "v3d_compiler.h"

nir_def *
v3d_nir_get_tlb_color(nir_builder *b, int rt, int sample,
                      unsigned component, unsigned num_components)
{
        assert(num_components > 0 && component + num_components <= 4);

        return nir_load_tlb_color_brcm(b, num_components, 32,
                                       nir_imm_int(b, rt),
                                       .base = sample,
                                       .component = component);
}

nir_def *
v3d_nir_get_tlb_depth_stencil(nir_builder *b, nir_io_semantics sem, unsigned sample)
{
        return nir_load_tlb_depth_stencil_brcm(b, .base = sample,
                                               .io_semantics = sem);
}

struct lower_tlb_load_state {
        struct v3d_compile *c;

        /* Number of components to read from each render target */
        uint8_t num_components[V3D_MAX_DRAW_BUFFERS];
};

/* All the reads from the same render target need to have the same size, so the
 * backend only has to emit one.
 */
static bool
gather_tlb_load_size(nir_builder *b, nir_intrinsic_instr *intr, void *data)
{
        const bool is_tile_image =
                intr->intrinsic == nir_intrinsic_load_tile_image;
        if (!is_tile_image && intr->intrinsic != nir_intrinsic_load_output)
                return false;

        nir_io_semantics sem = nir_intrinsic_io_semantics(intr);
        if (sem.location < FRAG_RESULT_DATA0)
                return false;

        unsigned rt = sem.location - FRAG_RESULT_DATA0;
        if (is_tile_image)
                rt += nir_src_as_uint(intr->src[0]);

        struct lower_tlb_load_state *state = data;
        const unsigned num_components =
                nir_intrinsic_component(intr) +
                util_last_bit(nir_def_components_read(&intr->def));
        state->num_components[rt] = MAX2(state->num_components[rt],
                                         num_components);

        return false;
}

/* The backend emits a single read for each render target and sample and reuses
 * its result, so it can't be inside control flow where it may be skipped.
 */
static nir_cursor
get_tlb_load_cursor(nir_intrinsic_instr *intr)
{
        nir_cf_node *node = &intr->instr.block->cf_node;
        if (node->parent->type == nir_cf_node_function)
                return nir_before_instr(&intr->instr);

        while (node->parent->type != nir_cf_node_function)
                node = node->parent;

        return nir_before_cf_node(node);
}

static bool
lower_tlb_load(nir_builder *b, nir_intrinsic_instr *intr, void *data)
{
        const bool is_tile_image =
                intr->intrinsic == nir_intrinsic_load_tile_image;
        if (!is_tile_image && intr->intrinsic != nir_intrinsic_load_output)
                return false;

        b->cursor = nir_before_instr(&intr->instr);

        struct lower_tlb_load_state *state = data;
        struct v3d_compile *c = state->c;

        nir_io_semantics sem = nir_intrinsic_io_semantics(intr);

        const bool is_color = sem.location != FRAG_RESULT_DEPTH &&
                              sem.location != FRAG_RESULT_STENCIL;

        unsigned rt = 0;
        if (is_color) {
                rt = sem.location - FRAG_RESULT_DATA0;
                if (is_tile_image)
                        rt += nir_src_as_uint(intr->src[0]);
        }

        unsigned component = nir_intrinsic_component(intr);
        unsigned num_components = intr->def.num_components;
        if (is_color && state->num_components[rt] <= component) {
                nir_def_replace(&intr->def,
                                nir_undef(b, num_components,
                                          intr->def.bit_size));
                return true;
        }
        if (is_color)
                num_components = state->num_components[rt] - component;

        unsigned num_samples = c->fs_key->msaa ? V3D_MAX_SAMPLES : 1;
        assert(num_samples > 0);

        nir_def *sample_id = NULL;
        if (num_samples > 1) {
                /* FIXME: if sample_id is a const value we don't need to emit loads
                 * for all the samples and then bcsel, we can load directly the sample
                 * we need.
                 */
                sample_id = is_tile_image ? intr->src[1].ssa :
                                            nir_load_sample_id(b);
        }

        b->cursor = get_tlb_load_cursor(intr);
        nir_def *samples[V3D_MAX_SAMPLES];
        for (unsigned i = 0; i < num_samples; i++) {
                samples[i] = is_color ?
                        v3d_nir_get_tlb_color(b, rt, i, component,
                                              num_components) :
                        v3d_nir_get_tlb_depth_stencil(b, sem, i);
        }

        b->cursor = nir_before_instr(&intr->instr);
        nir_def *out = samples[0];

        /* If msaa, run through every sample and, if it matches the current sample
         * id, use it.
         */
        for (unsigned i = 1; i < num_samples; i++) {
                nir_def *is_cur_sample = nir_ieq_imm(b, sample_id, i);
                out = nir_bcsel(b, is_cur_sample, samples[i], out);
        }

        /* TLB loads produce a vec4 result, so for D/S we need to
         * fill in missing components.
         */
        if (!is_color) {
                assert(component + num_components <= 4);
                if (sem.location == FRAG_RESULT_STENCIL)
                        out = nir_iand_imm(b, out, 0xff);

                nir_def *components[4] = {
                        out, nir_imm_int(b, 0), nir_imm_int(b, 0),
                        sem.location == FRAG_RESULT_DEPTH ?
                                nir_imm_float(b, 1.0f) : nir_imm_int(b, 1),
                };
                out = nir_vec(b, &components[component], num_components);
        }

        if (is_color)
                out = nir_resize_vector(b, out, intr->def.num_components);

        nir_def_replace(&intr->def, out);

        return true;
}

bool
v3d_nir_lower_tlb_loads(nir_shader *s, struct v3d_compile *c)
{
        struct lower_tlb_load_state state = { .c = c };
        nir_shader_intrinsics_pass(s, gather_tlb_load_size,
                                   nir_metadata_all, &state);

        return nir_shader_intrinsics_pass(s, lower_tlb_load,
                                          nir_metadata_control_flow,
                                          &state);
}
