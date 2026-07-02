module expr_demo(input a, input b, output y0, output y1);
wire t0;
assign y0 = a ? b : b;
assign t0 = a ? 1'b0 : 1'b0;
assign y1 = t0;
endmodule

