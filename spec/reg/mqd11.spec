# Layouts out of v11_structs.h, measured by gen/mkreg.py compiling a probe
# against the header, so every offset here is what the kernel's compiler
# put there. A bit line names the dword a bitfield lives in and its bits.

isa     reg
format  pkt
source  linux-v11_structs.h@7d0a66e4bb9081d75c82ec4957c50034cb0ea449

packet  cmqd                  2048
packet  gmqd                  2048

field   cmqd                 header                                       0   4
field   cmqd                 cp_mqd_base_addr_lo                        512   4
field   cmqd                 cp_mqd_base_addr_hi                        516   4
field   cmqd                 cp_hqd_active                              520   4
field   cmqd                 cp_hqd_vmid                                524   4
field   cmqd                 cp_hqd_persistent_state                    528   4
field   cmqd                 cp_hqd_pipe_priority                       532   4
field   cmqd                 cp_hqd_queue_priority                      536   4
field   cmqd                 cp_hqd_quantum                             540   4
field   cmqd                 cp_hqd_pq_base_lo                          544   4
field   cmqd                 cp_hqd_pq_base_hi                          548   4
field   cmqd                 cp_hqd_pq_rptr                             552   4
field   cmqd                 cp_hqd_pq_rptr_report_addr_lo              556   4
field   cmqd                 cp_hqd_pq_rptr_report_addr_hi              560   4
field   cmqd                 cp_hqd_pq_wptr_poll_addr_lo                564   4
field   cmqd                 cp_hqd_pq_wptr_poll_addr_hi                568   4
field   cmqd                 cp_hqd_pq_doorbell_control                 572   4
field   cmqd                 cp_hqd_pq_control                          580   4
field   cmqd                 cp_hqd_ib_control                          596   4
field   cmqd                 cp_hqd_iq_timer                            600   4
field   cmqd                 cp_hqd_eop_base_addr_lo                    660   4
field   cmqd                 cp_hqd_eop_base_addr_hi                    664   4
field   cmqd                 cp_hqd_eop_control                         668   4
field   cmqd                 cp_mqd_control                             648   4
field   cmqd                 cp_hqd_aql_control                         724   4
field   cmqd                 cp_hqd_pq_wptr_lo                          728   4
field   cmqd                 cp_hqd_pq_wptr_hi                          732   4
field   cmqd                 cp_hqd_dequeue_request                     608   4
field   cmqd                 cp_hqd_ctx_save_base_addr_lo               684   4
field   cmqd                 cp_hqd_ctx_save_base_addr_hi               688   4
field   cmqd                 cp_hqd_ctx_save_size                       708   4
field   cmqd                 cp_hqd_cntl_stack_size                     700   4
field   cmqd                 cp_hqd_hq_status0                          640   4
field   cmqd                 queue_doorbell_id0                         960   4
field   gmqd                 cp_mqd_base_addr                           512   4
field   gmqd                 cp_mqd_base_addr_hi                        516   4
field   gmqd                 cp_gfx_hqd_active                          520   4
field   gmqd                 cp_gfx_hqd_vmid                            524   4
field   gmqd                 cp_gfx_hqd_queue_priority                  536   4
field   gmqd                 cp_gfx_hqd_quantum                         540   4
field   gmqd                 cp_gfx_hqd_base                            544   4
field   gmqd                 cp_gfx_hqd_base_hi                         548   4
field   gmqd                 cp_gfx_hqd_rptr                            552   4
field   gmqd                 cp_gfx_hqd_rptr_addr                       556   4
field   gmqd                 cp_gfx_hqd_rptr_addr_hi                    560   4
field   gmqd                 cp_rb_wptr_poll_addr_lo                    564   4
field   gmqd                 cp_rb_wptr_poll_addr_hi                    568   4
field   gmqd                 cp_rb_doorbell_control                     572   4
field   gmqd                 cp_gfx_hqd_cntl                            580   4
field   gmqd                 cp_gfx_hqd_wptr                            596   4
field   gmqd                 cp_gfx_hqd_wptr_hi                         600   4
field   gmqd                 cp_gfx_mqd_control                         648   4
field   gmqd                 shadow_base_lo                               0   4
field   gmqd                 shadow_base_hi                               4   4
field   gmqd                 fence_address_lo                          2040   4
field   gmqd                 fence_address_hi                          2044   4


